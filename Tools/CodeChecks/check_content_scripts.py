#!/usr/bin/env python3
"""Runs the content scripts (Content/Python/*_content.py, *_setup.py, the test gallery) against a stand-in for
Unreal's `unreal` module built from the C++ headers. No Unreal needed, no asset touched.

Checked for every type of the project: class, struct, enum and enum value names, property names, whether the
editor may write them, value types, gameplay tags, native class paths, functions called on objects. Engine
types are accepted as they come: a name not listed in ENGINE below is reported, look it up once and add it.

Usage: python3 Tools/CodeChecks/check_content_scripts.py [-v] [--texts=file.json] [script name...]
--texts: writes the texts for the player that the scripts put in assets (Tools/Localization/update_texts.py).
"""
import collections, glob, json, os, re, runpy, sys, tempfile, traceback, types as pytypes

sys.dont_write_bytecode = True
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
PY = os.path.join(ROOT, 'Content', 'Python')
OPTIONS = list(sys.argv)     # the scripts get their own argv
VERBOSE = '-v' in sys.argv
ONLY = [a for a in sys.argv[1:] if not a.startswith('-') and not os.path.isdir(a)]    # check_all.py passes the repository
sys.path.insert(0, PY)
from game_setup.order import NAMES as ORDER  # noqa: E402  (the order setup_game.py runs them in)

ENGINE = set("""
AIController Actor ActorComponent AddNewSubobjectParams ARFilter Array AssetImportTask AssetRegistryHelpers AssetToolsHelpers
AttenuationDistanceModel AutoPossessAI BlendMode Blueprint BlueprintEditorLibrary BlueprintFactory Box Character Class
CollectionScalarParameter CollisionEnabled Color ComponentMobility CubeBuilder CustomInput CustomMaterialOutputType
DataAssetFactory DirectionalLight DirectionalLightComponent EditorActorSubsystem EditorAssetLibrary EditorLoadingAndSavingUtils
FilePath HorizTextAligment InputAction InputActionValueType InputAction_Factory IntPoint Key LevelEditorSubsystem LightUnits
LinearColor Map Material MaterialEditingLibrary MaterialExpressionCameraVectorWS MaterialExpressionComponentMask
MaterialExpressionCustom MaterialExpressionLinearInterpolate MaterialExpressionMultiply MaterialExpressionScalarParameter
MaterialExpressionTextureSampleParameter2D MaterialExpressionTime MaterialExpressionVectorParameter
MaterialExpressionVertexNormalWS MaterialFactoryNew MaterialParameterCollection MaterialParameterCollectionFactoryNew
MaterialProperty MaterialShadingModel Name Paths PlayerStart PointLight ReverbEffect ReverbEffectFactory ReverbSendMethod Rotator
SceneCapture2D SceneCaptureComponent2D SoundAttenuation SoundAttenuationFactory SoundAttenuationSettings SoundFactory SoundWave
StaticMeshActor SubobjectDataBlueprintFunctionLibrary SubobjectDataSubsystem Text TextRenderActor TopLevelAssetPath TriggerEvent
UnrealEditorSubsystem Vector Vector2D GameplayTag GameplayTagContainer SystemLibrary
AppMsgType EditorDialog MultiBlockType NavMeshBoundsVolume PythonScriptLibrary ScopedEditorTransaction ScopedSlowTask StaticMeshComponent
ToolMenuEntry ToolMenuStringCommandType ToolMenus WorldPartitionBlueprintLibrary
""".split())
# Engine parents with nothing of their own to set from a script.
BARE = {'UObject', 'UDataAsset', 'UPrimaryDataAsset', 'UDeveloperSettings', 'UGameInstanceSubsystem', 'UWorldSubsystem', 'UInterface', None}

player_texts = {}
problems, engine_props, engine_names, missing_assets = [], collections.Counter(), set(), {}
script_dir = PY


def where():
    for frame in reversed(traceback.extract_stack()):
        if frame.filename.startswith(PY) and frame.name not in ('setp', 'set_props', 'struct', 'behavior', 'tag', 'tags', 'make_tag', 'make_tags',
                                                                'tag_container', 'native_class', 'make_struct', 'fill', 'make'):
            return f'{os.path.relpath(frame.filename, PY)}:{frame.lineno}'
    return '?'


def problem(text):
    line = f'{where()}: {text}'
    if line not in problems:
        problems.append(line)


# ---- C++ headers ---------------------------------------------------------------------------------

def closing(t, i, a='(', b=')'):
    depth = 0
    while i < len(t):
        depth += (t[i] == a) - (t[i] == b)
        i += 1
        if depth == 0:
            return i
    return len(t)


def pythonize(name):
    out = ''
    for i, ch in enumerate(name):
        if ch.isupper() and i and name[i - 1] != '_' and (not name[i - 1].isupper() or (i + 1 < len(name) and name[i + 1].islower())):
            out += '_'
        out += ch.lower()
    return out


cpp = {}        # C++ name -> info
native_tags = set()
for base in ('Plugins', 'Source'):
    for folder, dirs, files in os.walk(os.path.join(ROOT, base)):
        dirs[:] = [d for d in dirs if d not in ('Binaries', 'Intermediate', 'Content', 'ThirdParty')]
        for name in files:
            if not name.endswith(('.h', '.cpp')):
                continue
            path = os.path.join(folder, name)
            with open(path, 'rb') as f:
                raw = f.read().decode('utf-8-sig', errors='replace')
            native_tags.update(re.findall(r'UE_DEFINE_GAMEPLAY_TAG\w*\s*\(\s*\w+\s*,\s*"([^"]+)"', raw))
            if not name.endswith('.h'):
                continue
            t = re.sub(r'"(?:\\.|[^"\\\n])*"|/\*.*?\*/|//[^\n]*', lambda m: m[0] if m[0][0] == '"' else ' ', raw, flags=re.S)
            module = re.search(r'Source[/\\](\w+)', path)[1]
            for m in re.finditer(r'^[ \t]*(UCLASS|USTRUCT|UENUM)\s*\(', t, re.M):
                end = closing(t, m.end() - 1)
                d = re.match(r'\s*(?:enum\s+class|class|struct|enum|namespace)\s+(?:\w+_API\s+)?(\w+)\s*(?:final\s*)?(:[^{]*)?\{', t[end:])
                if not d:
                    continue
                start = end + d.end()
                body = t[start:closing(t, start - 1, '{', '}') - 1]
                parent = re.match(r':\s*(?:public\s+)?(\w+)', d[2] or '')
                info = cpp[d[1]] = {'kind': m[1], 'spec': t[m.end():end - 1], 'module': module, 'props': {}, 'funcs': {}, 'values': [],
                                    'parent': parent[1] if parent and m[1] != 'UENUM' else None}
                if m[1] == 'UENUM':
                    flat = re.sub(r'UMETA\s*\((?:"[^"]*"|[^()"]|\([^()]*\))*\)', '', body)
                    info['values'] = [v for v in re.findall(r'(?:^|,)\s*(\w+)', flat)]
                    continue
                for p in re.finditer(r'\b(UPROPERTY|UFUNCTION)\s*\(', body):
                    stop = closing(body, p.end() - 1)
                    spec = body[p.end():stop - 1]
                    if p[1] == 'UPROPERTY':
                        q = re.match(r'\s*([^;={]+?)\s*(\w+)\s*(?:\[[^\]]*\]\s*)?(?::\s*1\s*)?(?:=|;|\{)', body[stop:])
                        if q:
                            info['props'][q[2]] = (' '.join(q[1].split()), re.sub(r'"[^"]*"', '', spec))
                    else:
                        q = re.match(r'[^;{(]*?([\w:<>,\*&\s]+?[\s\*&>])(\w+)\s*\(', body[stop:])
                        if q:
                            info['funcs'][q[2]] = (' '.join(q[1].split()), spec)

project_tags = set()
for ini in glob.glob(os.path.join(ROOT, 'Config', '**', '*.ini'), recursive=True):
    with open(ini, encoding='utf-8', errors='replace') as f:
        project_tags.update(re.findall(r'Tag(?:Name)?="([^"]+)"', f.read()))
for path in glob.glob(os.path.join(ROOT, 'Plugins', '*', 'Config', 'Tags', '*.ini')):
    with open(path, encoding='utf-8', errors='replace') as f:
        project_tags.update(re.findall(r'Tag="([^"]+)"', f.read()))
all_tags = set()
for name in project_tags | native_tags:
    parts = name.split('.')
    all_tags.update('.'.join(parts[:i + 1]) for i in range(len(parts)))


# ---- Stand-ins -----------------------------------------------------------------------------------

class Loose:
    """Something of the engine: everything goes."""
    def __init__(self, label='?', *args, **kw):
        self.__dict__['_label'] = label

    def __getattr__(self, name):
        if name.startswith('__'):
            raise AttributeError(name)
        return Loose(f'{self._label}.{name}')

    def __setattr__(self, name, value): pass
    def __call__(self, *a, **k): return Loose(self._label + '()')
    def __iter__(self): return iter(())
    def __len__(self): return 0
    def __bool__(self): return True
    def __getitem__(self, i): return Loose(self._label + '[]')
    def __str__(self): return self._label
    def __float__(self): return 1.0
    def __int__(self): return 1
    def __eq__(self, other): return self is other
    def __hash__(self): return id(self)
    for op in ('add', 'radd', 'sub', 'rsub', 'mul', 'rmul', 'truediv', 'neg'):
        exec(f'def __{op}__(self, *a): return self')
    for op in ('lt', 'le', 'gt', 'ge'):
        exec(f'def __{op}__(self, other): return False')


class ClassRef:
    """unreal.Class"""
    def __init__(self, cls): self.cls = cls
    def __eq__(self, o): return isinstance(o, ClassRef) and o.cls is self.cls
    def __hash__(self): return hash(self.cls)
    def get_name(self): return self.cls.__name__
    def get_path_name(self): return '/Script/' + self.cls.__name__
    def is_child_of(self, o): return issubclass(self.cls, o.cls if isinstance(o, ClassRef) else o)
    def static_class(self): return self


class Name(str):
    def __new__(cls, v=''): return str.__new__(cls, v)
    def is_none(self): return self in ('', 'None')


class Text(str):
    @staticmethod
    def cast(v): return Text(v)


class TableText(Text):
    """What game_text.text() returns: a text of Content/Texts/Game.csv, translatable."""


def table_text(words, context=''):
    words = str(words)
    if words.strip():
        player_texts.setdefault(words if not context else f'{context}|{words}', {'words': words, 'context': context, 'from': where().split(':')[0]})
    return TableText(words)


class EnumValue:
    def __init__(self, enum, name): self.enum, self.name = enum, name
    def __repr__(self): return f'{self.enum}.{self.name}'


class Meta(type):
    def __getattr__(cls, name):
        if name.startswith('__') or name in ('_cpp', '_engine'):
            raise AttributeError(name)
        for c in cls.__mro__:
            for func, (result, spec) in cpp.get(c.__dict__.get('_cpp'), {}).get('funcs', {}).items():
                if pythonize(func) == name and re.search(r'Blueprint(Callable|Pure)', spec):
                    return lambda *a, **k: make_default(result, None)
        if getattr(cls, '_engine', False):
            return Loose(f'{cls.__name__}.{name}')
        problem(f'{cls.__name__} has no {name}')
        raise AttributeError(name)


def find_prop(cls, name):
    for c in cls.__mro__:
        for prop, (kind, spec) in cpp.get(c.__dict__.get('_cpp'), {}).get('props', {}).items():
            short = prop[1:] if re.match(r'b[A-Z]', prop) and re.match(r'(uint8|bool)\b', kind) else prop
            if name.lower() == prop.lower() or name == pythonize(short):
                return prop, kind, spec
    return None


class Wrapped(metaclass=Meta):
    _engine = False

    def __init__(self, *args, **kw):
        self.__dict__['_values'] = {}
        for key, value in kw.items():
            self._write(key, value, attribute=True)
        if args and not self._engine:
            problem(f'{type(self).__name__} built with positional arguments: use names')

    @classmethod
    def static_class(cls): return ClassRef(cls)
    def get_class(self): return ClassRef(type(self))
    def get_name(self): return type(self).__name__ + '_0'
    def get_path_name(self): return '/Game/' + self.get_name()
    def get_fname(self): return Name(self.get_name())
    def get_actor_label(self): return self.get_name()
    def copy(self): return self
    def __bool__(self): return True

    def _missing(self, name):
        parent = next((c for c in type(self).__mro__ if c.__dict__.get('_engine') and c is not Wrapped), None)
        if parent is None or 'U' + parent.__name__ in BARE:
            problem(f'{type(self).__name__} has no property {name}')
            raise Exception(f'no property {name}')
        engine_props[f'{parent.__name__}.{name}'] += 1

    def _write(self, name, value, attribute=False):
        found = find_prop(type(self), name)
        if not found:
            self._missing(name)
            self._values[name] = value
            return
        prop, kind, spec = found
        label = f'{type(self).__name__}.{prop}'
        words = set(re.findall(r'\w+', spec))
        if not words & {'EditAnywhere', 'EditDefaultsOnly', 'EditInstanceOnly', 'BlueprintReadWrite'}:
            problem(f'{label} cannot be written from a script ({spec.strip() or "no specifier"})')
            raise Exception('read only')
        if attribute and not words & {'BlueprintReadWrite', 'BlueprintReadOnly'}:
            problem(f'{label} is not visible in Blueprint: use set_editor_property')
            raise Exception('not visible')
        why = mismatch(kind, value)
        if why:
            problem(f'{label} ({kind}): {why}')
            raise Exception(why)
        self._values[prop] = list(value) if isinstance(value, (list, tuple)) and kind.startswith(('TArray', 'TSet')) else value

    def set_editor_property(self, name, value, *a): self._write(str(name), value)

    def set_editor_properties(self, values):
        for key, value in values.items():
            self._write(key, value)

    def get_editor_property(self, name):
        found = find_prop(type(self), str(name))
        if not found:
            self._missing(name)
            return self._values.get(name, Loose(name))
        prop, kind, spec = found
        if not re.search(r'\b(Edit|Visible|Blueprint)', spec):
            problem(f'{type(self).__name__}.{prop} cannot be read from a script')
            raise Exception('hidden')
        if prop not in self._values:
            self._values[prop] = make_default(kind, type(self))
        return self._values[prop]

    def __getattr__(self, name):
        if name.startswith('__') or name == '_values':
            raise AttributeError(name)
        found = find_prop(type(self), name)
        if found and 'Blueprint' in found[2]:
            return self.get_editor_property(name)
        for c in type(self).__mro__:
            for func, (result, spec) in cpp.get(c.__dict__.get('_cpp'), {}).get('funcs', {}).items():
                if pythonize(func) == name and re.search(r'Blueprint(Callable|Pure)', spec):
                    return lambda *a, **k: make_default(result, None)
        if any(c.__dict__.get('_engine') and 'U' + c.__name__ not in BARE for c in type(self).__mro__ if c is not Wrapped):
            engine_props[f'{type(self).__name__}.{name} (attribute)'] += 1
            return self._values.get(name) or Loose(f'{type(self).__name__}.{name}')
        problem(f'{type(self).__name__} has no {name}')
        raise AttributeError(name)

    def __setattr__(self, name, value):
        self._write(name, value, attribute=True)

    def import_text(self, text):
        names = re.findall(r'TagName="([^"]*)"', text)
        for name in names:
            if name not in all_tags:
                problem(f'gameplay tag {name} does not exist')
                return False
        self.__dict__['tag_names'] = names
        return True

    def export_text(self):
        return ','.join(f'(TagName="{name}")' for name in self.__dict__.get('tag_names', []))

    def get_component_by_class(self, cls):
        cls = cls.cls if isinstance(cls, ClassRef) else cls
        made = self.__dict__.setdefault('_components', {})
        for prop, kind in ((p, k) for c in type(self).__mro__ for p, (k, s) in cpp.get(c.__dict__.get('_cpp'), {}).get('props', {}).items()):
            word = re.search(r'\b([UA]\w+)', kind)
            if word and issubclass(py_class(word[1]), cls) and not getattr(cls, '_engine', False):
                return made.setdefault(cls, cls())
        return made.get(cls)


class Engine(Wrapped):
    _engine = True

    def __getattr__(self, name):
        if name.startswith('__') or name == '_values':
            raise AttributeError(name)
        return self._values.get(name, Loose(f'{type(self).__name__}.{name}'))


made_classes = {}
ALIASES = {'FVector': 'Vector', 'FVector2D': 'Vector2D', 'FRotator': 'Rotator', 'FLinearColor': 'LinearColor', 'FColor': 'Color'}


def py_class(name):
    """Python class of a C++ type (project or engine)."""
    if name not in made_classes:
        info = cpp.get(name)
        if info:
            parent = py_class(info['parent']) if info['parent'] else Wrapped
            made_classes[name] = Meta(name[1:], (parent,), {'_cpp': name, '_engine': False})
        else:
            made_classes[name] = Meta(name[1:], (Engine,), {'_engine': True})
    return made_classes[name]


def split_args(kind):
    inner, depth, out, cur = kind[kind.index('<') + 1:kind.rindex('>')], 0, [], ''
    for ch in inner:
        depth += (ch == '<') - (ch == '>')
        if ch == ',' and not depth:
            out.append(cur.strip())
            cur = ''
        else:
            cur += ch
    return out + [cur.strip()]


NUMBERS = {'float', 'double', 'int32', 'uint8', 'int64', 'uint32', 'int', 'uint16', 'uint64'}


def core(kind):
    return re.sub(r'\b(const|class|struct|enum)\b|[&]', '', kind).strip()


def make_default(kind, owner):
    kind = core(kind)
    if kind.startswith(('TArray', 'TSet')):
        return []
    if kind.startswith('TMap'):
        return {}
    if kind in NUMBERS:
        return 0
    if kind in ('bool', 'void') or kind.startswith('uint8'):
        return False
    if kind in ('FString', 'FText', 'FName'):
        return ''
    if kind in cpp and cpp[kind]['kind'] == 'USTRUCT' or kind.startswith('F'):
        return py_class(kind)()
    if kind in cpp and cpp[kind]['kind'] == 'UENUM':
        return EnumValue(kind[1:], '?')
    word = re.search(r'\b([UA]\w+)', kind)
    if word and owner and word[1].endswith('Component') and not kind.startswith(('TSubclassOf', 'TSoft')):
        return py_class(word[1])()
    return None


def mismatch(kind, value):
    """Why Unreal would refuse this value, or None."""
    kind = core(kind)
    if isinstance(value, Loose):
        return None
    got = f'got {type(value).__name__} {str(value)[:60]!r}'
    if kind == 'bool' or kind == 'uint8' and isinstance(value, bool):
        return None if isinstance(value, (bool, int)) else got
    if kind in NUMBERS:
        return None if isinstance(value, (int, float)) and not isinstance(value, bool) else got
    if kind == 'FText' and isinstance(value, str) and value.strip() and not isinstance(value, TableText) and 'test_gallery' not in where():
        return got + ': a text for the player goes through game_text.text(), or it stays in French in every language'
    if kind in ('FString', 'FName', 'FText'):
        return None if isinstance(value, str) and (kind != 'FName' or not isinstance(value, Text)) else got
    if kind.startswith(('TArray', 'TSet')):
        if isinstance(value, (str, dict)) or not hasattr(value, '__iter__'):
            return got
        return next((w for w in (mismatch(split_args(kind)[0], v) for v in value) if w), None)
    if kind.startswith('TMap'):
        if not isinstance(value, dict):
            return got
        a, b = split_args(kind)[:2]
        return next((w for k, v in value.items() for w in (mismatch(a, k), mismatch(b, v)) if w), None)
    if kind.startswith('TEnumAsByte'):
        kind = split_args(kind)[0].split('::')[0]
    if kind in cpp and cpp[kind]['kind'] == 'UENUM':
        return None if isinstance(value, EnumValue) and value.enum == kind[1:] else got
    if kind.startswith(('TSubclassOf', 'TSoftClassPtr')):
        base = py_class(split_args(kind)[0])
        if value is None:
            return None
        cls = value.cls if isinstance(value, ClassRef) else value
        if not isinstance(cls, type):
            return got
        return None if issubclass(cls, base) or getattr(cls, '_engine', False) or base._engine else f'{cls.__name__} is not a {base.__name__}'
    if re.match(r'(TObjectPtr|TSoftObjectPtr|TWeakObjectPtr)\b|.*\*$', kind):
        if value is None:
            return None
        base = py_class(split_args(kind)[0] if '<' in kind else kind.rstrip('* '))
        if not isinstance(value, Wrapped):
            return got
        return None if base.__name__ == 'Object' or isinstance(value, base) or type(value)._engine and base._engine else got
    if kind.startswith('F'):
        if kind == 'FSoftObjectPath':
            return None if isinstance(value, (str, Wrapped)) else got
        return None if isinstance(value, py_class(kind)) or isinstance(value, Wrapped) and not {kind, 'F' + type(value).__name__} & set(cpp) \
            and type(value).__name__ == kind[1:] else got
    return None


# ---- Assets ----------------------------------------------------------------------------------------

store = {}      # package path -> object


def package(path):
    return str(path).split('.')[0]


def on_disk(path):
    path = package(path)
    if path.startswith('/Engine/'):
        return True
    rel = path.replace('/Game/', 'Content/', 1)
    return path.startswith('/Game/') and any(os.path.exists(os.path.join(ROOT, rel + e)) for e in ('.uasset', '.umap'))


def does_asset_exist(path):
    if package(path) in store or on_disk(path):
        return True
    missing_assets.setdefault(package(path), where())
    return False


def load_asset(path, *a, **k):
    if package(path) not in store:
        if not does_asset_exist(path):
            return None
        store[package(path)] = Loose(package(path))
        store[package(path)].__dict__['get_name'] = lambda: package(path).rsplit('/', 1)[1]
    return store[package(path)]


class BlueprintAsset(Loose):
    def __init__(self, parent):
        Loose.__init__(self, 'Blueprint')
        self.__dict__['parent'] = parent

    def generated_class(self): return ClassRef(self.parent) if self.parent else Loose('class')


def create_asset(name, directory, cls, factory=None, *a, **k):
    path = f'{directory}/{name}'
    if path in store or on_disk(path):
        problem(f'{path} is created but exists already')
    cls = cls.cls if isinstance(cls, ClassRef) else cls
    if cls is None:   # the factory decides
        cls = Engine
    if cls.__name__ == 'Blueprint':
        parent = factory._values.get('parent_class') if factory is not None else None
        store[path] = BlueprintAsset(parent.cls if isinstance(parent, ClassRef) else parent if isinstance(parent, type) else None)
    else:
        if abstract(cls):
            problem(f'{cls.__name__} is abstract')
        store[path] = cls()
        store[path].__dict__['get_name'] = lambda: name
    return store[path]


def abstract(cls):
    return bool(re.search(r'\bAbstract\b', cpp.get(cls.__dict__.get('_cpp'), {}).get('spec', '')))


def new_object(cls, outer=None, name=None, *a, **k):
    cls = cls.cls if isinstance(cls, ClassRef) else cls
    if isinstance(cls, Loose):
        return Loose('object')
    if abstract(cls):
        problem(f'{cls.__name__} is abstract')
    return cls()


def duplicate_asset(source, target):
    if not does_asset_exist(source):
        return None
    found = load_asset(source)
    store[package(target)] = BlueprintAsset(found.parent if isinstance(found, BlueprintAsset) else None)
    return store[package(target)]


def import_asset_tasks(tasks):
    for task in tasks:
        if not os.path.isfile(task._values['filename']):
            problem('no file ' + task._values['filename'])
        store[f'{task._values["destination_path"]}/{task._values["destination_name"]}'] = py_class('USoundWave')()


def load_class(outer, path):
    m = re.fullmatch(r'/Script/(\w+)\.(\w+)', path)
    if not m:
        return load_asset(path) and Loose(path)
    for prefix in 'UA':
        info = cpp.get(prefix + m[2])
        if info:
            if info['module'] != m[1]:
                problem(f'{path}: {m[2]} is in module {info["module"]}')
                return None
            return ClassRef(py_class(prefix + m[2]))
    if os.path.isdir(os.path.join(ROOT, 'Plugins', m[1])) or m[1] == 'Millionnaires':
        problem(f'{path} does not exist')
        return None
    engine_names.add(path)
    return ClassRef(py_class('U' + m[2]))


def spawn(cls, *a, **k):
    cls = cls.cls if isinstance(cls, ClassRef) else cls
    if isinstance(cls, Loose) or cls is None:
        return Loose('actor')
    if abstract(cls):
        problem(f'{cls.__name__} is abstract: cannot be placed')
        return None
    return cls()


class Subobjects(Loose):
    def k2_gather_subobject_data_for_blueprint(self, bp): return [('root', bp, None)]
    def k2_gather_subobject_data_for_instance(self, actor): return [('root', actor, None)]

    def add_new_subobject(self, params):
        cls = params._values.get('new_class')
        cls = cls.cls if isinstance(cls, ClassRef) else cls
        made = cls()
        owner = params._values['parent_handle'][1]
        if isinstance(owner, Wrapped):
            owner.__dict__.setdefault('_components', {})[cls] = made
        return ('sub', owner, made), Text('')


class SubobjectLibrary:
    is_handle_valid = staticmethod(lambda h: True)
    get_data = staticmethod(lambda h: h)
    get_associated_object = staticmethod(lambda d: d[2])
    get_object = get_associated_object
    get_variable_name = staticmethod(lambda d: Name('None'))


defaults = {}


def get_default_object(cls):
    cls = cls.cls if isinstance(cls, ClassRef) else cls
    return defaults.setdefault(cls, cls()) if isinstance(cls, type) else Loose('CDO')


class AssetLibrary:
    does_asset_exist = staticmethod(does_asset_exist)
    load_asset = staticmethod(load_asset)
    duplicate_asset = staticmethod(duplicate_asset)
    save_asset = save_loaded_asset = save_directory = make_directory = staticmethod(lambda *a, **k: True)
    does_directory_exist = staticmethod(lambda d: any(p.startswith(d.rstrip('/') + '/') for p in store)
                                        or os.path.isdir(os.path.join(ROOT, d.replace('/Game/', 'Content/', 1))))

    @staticmethod
    def list_assets(folder, recursive=True, include_folder=False):
        return [p + '.' + p.rsplit('/', 1)[1] for p in store if p.startswith(folder.rstrip('/') + '/')]

    @staticmethod
    def load_blueprint_class(path):
        found = load_asset(path)
        return found.generated_class() if found else None


logs = []


def note(level):
    def write(message):
        logs.append((level, message))
        if VERBOSE or level != 'log':
            print(f'    {level}: {message}')
    return write


class EnumClass:
    def __init__(self, name): self.name = name

    def __getattr__(self, value):
        info = cpp.get('E' + self.name)
        if info and value not in [pythonize(v).upper() for v in info['values']]:
            problem(f'{self.name} has no value {value} ({", ".join(pythonize(v).upper() for v in info["values"])})')
            raise AttributeError(value)
        return EnumValue(self.name, value)


class Unreal(pytypes.ModuleType):
    def __getattr__(self, name):
        if name.startswith('__'):
            raise AttributeError(name)
        if 'E' + name in cpp and cpp['E' + name]['kind'] == 'UENUM':
            return EnumClass(name)
        for prefix in 'UAF':
            if prefix + name in cpp:
                return py_class(prefix + name)
        if name not in ENGINE:
            problem(f'unreal.{name} is not a type of the project, nor a known engine name')
            raise AttributeError(name)
        return py_class(('F' if name in ('Vector', 'Vector2D', 'Rotator', 'LinearColor', 'Color', 'GameplayTag', 'GameplayTagContainer', 'Key',
                                         'IntPoint', 'FilePath', 'SoundAttenuationSettings') else 'U') + name)


def build_module():
    u = Unreal('unreal')
    u.log, u.log_warning, u.log_error = note('log'), note('warning'), note('error')
    u.Name, u.Text, u.Map, u.Array = Name, Text, lambda key, value: {}, lambda kind: []
    u.load_asset, u.load_class, u.new_object, u.get_default_object = load_asset, load_class, new_object, get_default_object
    u.load_package = u.find_asset = load_asset
    u.EditorAssetLibrary = AssetLibrary
    u.AssetToolsHelpers = Loose('AssetToolsHelpers')
    tools = Loose('AssetTools')
    tools.__dict__.update(create_asset=create_asset, import_asset_tasks=import_asset_tasks, duplicate_asset=lambda n, d, s: duplicate_asset('', d + '/' + n))
    u.AssetToolsHelpers.__dict__['get_asset_tools'] = lambda: tools
    u.BlueprintEditorLibrary = Loose('BlueprintEditorLibrary')
    actors = Loose('EditorActorSubsystem')
    actors.__dict__.update(spawn_actor_from_class=spawn)
    u.SubobjectDataBlueprintFunctionLibrary = SubobjectLibrary
    u.get_engine_subsystem = lambda c: Subobjects('SubobjectDataSubsystem')
    u.get_editor_subsystem = lambda c: actors if c.__name__ == 'EditorActorSubsystem' else Loose(c.__name__)
    paths = Loose('Paths')
    paths.__dict__.update(project_dir=lambda: ROOT + '/', project_content_dir=lambda: ROOT + '/Content/', project_config_dir=lambda: ROOT + '/Config/',
                          project_saved_dir=lambda: tempfile.gettempdir() + '/fake_saved/', convert_relative_path_to_full=lambda p, *a: p)
    u.Paths = paths
    for name in ('EditorLoadingAndSavingUtils', 'MaterialEditingLibrary', 'AssetRegistryHelpers', 'SystemLibrary'):
        setattr(u, name, Loose(name))
    return u


sys.modules['unreal'] = build_module()
import game_text  # noqa: E402
game_text.text = table_text
todo = [s for s in ORDER + ['tg_build'] if not ONLY or s in ONLY]
for script in todo:
    before = len(problems)
    if VERBOSE or ONLY:
        print('== ' + script)
    sys.argv = [script + '.py']
    try:
        runpy.run_path(os.path.join(PY, script + '.py'), run_name='__main__')
    except SystemExit:
        pass
    except Exception as exc:
        last = traceback.extract_tb(exc.__traceback__)[-1]
        problems.append(f'{script}: stopped by {type(exc).__name__}: {exc} ({os.path.basename(last.filename)}:{last.lineno})')
        if VERBOSE:
            traceback.print_exc()
if not ONLY:
    import setup_tools_cases
    problems += setup_tools_cases.run(globals())
for option in OPTIONS:
    if option.startswith('--texts='):
        with open(option[8:], 'w', encoding='utf-8') as f:
            json.dump(list(player_texts.values()), f, ensure_ascii=False, indent=1)
by_name = {p.rsplit('/', 1)[1]: p for p in store}
for path, line in missing_assets.items():
    real = by_name.get(path.rsplit('/', 1)[1])
    if path not in store and real:
        problems.append(f'{line}: {path} does not exist, {real} does')
if not ONLY:    # paths written in the config and in C++: on disk, or made by a script
    files = glob.glob(os.path.join(ROOT, 'Config', '*.ini')) + glob.glob(os.path.join(ROOT, 'Plugins', '*', 'Source', '**', '*.[ch]*'), recursive=True)
    for path in files:
        with open(path, encoding='utf-8', errors='replace') as f:
            for number, line in enumerate(f, 1):
                if line.lstrip().startswith((';', '//', '*')) or 'Redirects=' in line or '/Game/Path/' in line:
                    continue
                for found in re.findall(r'/Game/[\w\-/]+\.\w+', line):
                    if package(found) not in store and not on_disk(found):
                        problems.append(f'{os.path.relpath(path, ROOT)}:{number}: {package(found)} does not exist and no script makes it')
listed = {s + '.py' for s in ORDER} | {'reorganize_content.py'}
for path in glob.glob(PY + '/*_content.py') + glob.glob(PY + '/*_setup.py'):
    if os.path.basename(path) not in listed:
        problems.append(f'{os.path.basename(path)} is not in Content/Python/game_setup/order.py')
if VERBOSE:
    print('Engine properties and functions used (accepted as they are):\n  ' + '\n  '.join(sorted(engine_props)))
    print('Engine classes loaded by path:\n  ' + '\n  '.join(sorted(engine_names)))
    print('Assets looked for and absent:\n  ' + '\n  '.join(f'{p}  ({w})' for p, w in sorted(missing_assets.items()) if p not in store))
for p in problems:
    print(p)
print(f'{len(problems)} problem(s), {len(todo)} script(s) run, {len(store)} assets made or loaded.')
sys.exit(1 if problems else 0)
