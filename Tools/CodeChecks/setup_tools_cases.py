"""Cases for setup_game.py, check_level.py and the editor menu, played by check_content_scripts.py on its stand-in
engine once every content script has run. run(env) returns a list of problems, like the rest of that file.

A level is a list of fake actors made from the C++ headers: a rule that names a class or a property that does
not exist is reported.
"""
import importlib


class Point(object):
    def __init__(self, x=0.0, y=0.0, z=0.0): self.x, self.y, self.z = x, y, z


class Context(object):
    """ScopedSlowTask, ScopedEditorTransaction."""
    def __init__(self, *a): pass
    def __enter__(self): return self
    def __exit__(self, *exc): return False
    def make_dialog(self, *a): pass
    def should_cancel(self): return False
    def enter_progress_frame(self, *a): pass


class World(object):
    """The level under test."""
    def __init__(self, env):
        self.env, self.unreal = env, env['sys'].modules['unreal']
        self.actors, self.selected, self.game_mode = [], [], True

    # What Level asks the editor
    def get_name(self): return 'L_Case'
    def get_world_settings(self): return self
    def get_editor_property(self, name): return self.game_mode if name == 'default_game_mode' else None
    def get_editor_world(self): return self
    def get_all_level_actors(self): return self.actors
    def set_selected_level_actors(self, actors): self.selected = actors
    def is_in_play_in_editor(self): return False

    # What a case asks
    def tag(self, name):
        made = self.unreal.GameplayTag()
        if not made.import_text(f'(TagName="{name}")'):
            raise Exception('unknown tag ' + name)
        return made

    def tags(self, *names):
        made = self.unreal.GameplayTagContainer()
        made.import_text(','.join(f'(TagName="{name}")' for name in names))
        return made

    def add(self, cls, label, at=(0, 0, 0), parts=(), streams=False, tags=(), **values):
        actor = self.env['py_class'](cls)()
        for name, value in values.items():
            actor.set_editor_property(name, value)
        state = actor.__dict__
        state['_streams'] = streams
        own = [actor.get_editor_property(p) for c in type(actor).__mro__
               for p, (kind, spec) in self.env['cpp'].get(c.__dict__.get('_cpp'), {}).get('props', {}).items() if 'Component>' in kind and 'Array' not in kind and self.env['re'].search(r'\b(Edit|Visible|Blueprint)', spec)]
        for part in own:
            if type(part).__name__.endswith('MeshComponent'):
                part._values.update(static_mesh=None, skeletal_mesh_asset=None)
        state['parts'] = [p for p in own if p is not None] + list(parts)
        state['get_components_by_class'] = lambda c: [p for p in state['parts'] if isinstance(p, c)]
        state['get_actor_label'] = lambda: label
        state['get_actor_location'] = lambda: Point(*at)
        state['get_attach_parent_actor'] = lambda: None
        state['modify'] = lambda: True
        read, write = actor.get_editor_property, actor.set_editor_property

        def get(name):
            return state['_streams'] if name == 'is_spatially_loaded' else list(tags) if name == 'tags' else read(name)

        def put(name, value):
            if name == 'is_spatially_loaded':
                state['_streams'] = value
            else:
                write(name, value)
        state['get_editor_property'], state['set_editor_property'] = get, put
        self.actors.append(actor)
        return actor

    def part(self, cls, **values):
        made = self.env['py_class'](cls)()
        for name, value in values.items():
            made.set_editor_property(name, value)
        return made

    def volume(self, cls, label, half=400.0, at=(0, 0, 0), **values):
        actor = self.add(cls, label, at, **values)
        box = actor.get_editor_property('box')
        where = Point(*at)
        box.__dict__['get_unscaled_box_extent'] = lambda: Point(half, half, half)
        box.__dict__['get_world_transform'] = lambda: box
        box.__dict__['inverse_transform_location'] = lambda p: Point(p.x - where.x, p.y - where.y, p.z - where.z)
        return actor

    def repair(self, label, name, zone, problem=None, objective=True, **more):
        parts = [self.part('UMissionObjectiveComponent', ObjectiveTag=self.tag(name))] if objective else []
        actor = self.add('ARepairPoint', label, (9000, 0, 0), parts, **more)
        actor.get_editor_property('mesh').set_editor_property('static_mesh', actor)
        point = actor.get_editor_property('repair')
        point.set_editor_property('RepairTag', self.tag(name))
        point.set_editor_property('Zone', self.tag(zone))
        if problem:
            point.set_editor_property('ProblemTag', self.tag(problem))
        return actor

    def minimum(self, **relay):
        """The level of step 1, complete."""
        self.volume('AMissionAreaVolume', 'Area', AreaTag=self.tag('Area.ControlRoom'))
        self.add('UPlayerStart', 'Start', (50, 0, 0))
        board = self.env['load_asset']('/Game/30-Game_Settings/Data/Terminals/DA_Terminal_ControlRoom')
        self.add('ATerminalActor', 'Board', Definition=board, TerminalId='ControlRoom', bNeedsPower=False)
        self.actors[-1].get_editor_property('body').set_editor_property('static_mesh', board)
        self.repair('Relay', 'Objective.SubstationB.Relay', 'Zone.Technical.Substation', 'Incident.Power', **relay)
        self.add('AShipPointLamp', 'Lamp', ZoneType=self.tag('Zone.Technical.Substation'))
        self.volume('AZoneVolume', 'ZoneRoom', ZoneTag=self.tag('Zone.Command.ControlRoom'))
        return self


def run(env):
    problems = []
    unreal = env['sys'].modules['unreal']
    logs = env['logs']
    quiet = env['VERBOSE']

    def expect(condition, text):
        if not condition:
            problems.append('setup tools: ' + text)

    unreal.ScopedSlowTask = unreal.ScopedEditorTransaction = Context
    subsystem = unreal.get_editor_subsystem
    current = {'world': World(env)}
    editor = ('EditorActorSubsystem', 'UnrealEditorSubsystem', 'LevelEditorSubsystem')
    unreal.get_editor_subsystem = lambda c: current['world'] if c.__name__ in editor else subsystem(c)

    class Descriptions(object):
        """Every level of the cases is partitioned."""
        loaded = []
        get_actor_descs = staticmethod(lambda: [type('Desc', (), {'guid': 1})()])
        load_actors = staticmethod(lambda guids: Descriptions.loaded.extend(guids))
    unreal.WorldPartitionBlueprintLibrary = Descriptions

    from game_setup import checker, menu, order, rules, runner
    for module in (runner, rules, checker, menu):
        importlib.reload(module)

    say = unreal.log, unreal.log_warning, unreal.log_error
    if not quiet:
        unreal.log = unreal.log_warning = unreal.log_error = lambda text, *a: logs.append(('case', text))
    try:
        # ---- The launcher: a second run changes nothing, a script that breaks does not stop the others.
        expect(not runner.blockers() and not runner.doubts(), f'preflight complains: {runner.blockers() + runner.doubts()}')
        made = len(env['store'])
        results = runner.run()
        expect(list(results or ()) == order.NAMES, 'the launcher did not run every script')
        expect(len(env['store']) == made, 'a second run made new assets')
        crashed = {n: p for n, p in (results or {}).items() if any('arrêté' in t for t in p)}
        expect(not crashed, f'stopped: {crashed}')
        for name, found in (results or {}).items():
            if quiet and found:
                print(f'    launcher, {name}: {found}')
        real = runner.runpy
        runner.runpy = type('Broken', (), {'run_path': staticmethod(lambda path, **k: 1 / 0 if 'metro' in path else None)})
        results = runner.run(only=['metro_content', 'zero_gravity_setup.py'])
        expect(set(results) == {'metro_content', 'zero_gravity_setup'} and 'ZeroDivisionError' in results['metro_content'][0]
               and not results['zero_gravity_setup'], f'a broken script is not reported: {results}')
        runner.runpy = real
        expect(runner.choose(start='campaign_content')[0] == 'campaign_content', '--from')
        with runner.Listener() as heard:
            for text in ('[x] ! bad', '[x]   ! worse', '[x] ! bad', '[x] fine!'):
                unreal.log(text)
            unreal.log_warning('[x] careful')
        expect(heard.problems == ['bad', 'worse', 'careful'], f'listener: {heard.problems}')

        # ---- The checker
        def check(build, **options):
            world = current['world'] = World(env)
            build(world)
            entries, _ = checker.run(**options)
            for entry in entries:
                expect('arrêtée' not in entry.what, entry.what)
            return world, entries

        def has(entries, kind, words, label=None):
            return any(e.kind == kind and words in e.what and (label is None or e.actor is not None and e.actor.get_actor_label() == label)
                       for e in entries)

        world, entries = check(lambda w: None)
        expect(not checker.verdict(entries)[0], 'an empty level is said ready')
        for words in ('zone de départ', 'tableau de bord', 'relais'):
            expect(has(entries, checker.LACKS, words), f'empty level: nothing about "{words}"')

        world, entries = check(lambda w: w.minimum())
        blocking = [e.what for e in entries if e.number and e.step == 1 and 'Le joueur n\'a pas' not in e.what]
        expect(not blocking, f'the minimum level is refused: {blocking}')
        expect(has(entries, checker.ABSENT, "Lits d'infirmerie"), 'step 2 not reported as not placed')

        def broken(w):
            w.minimum(streams=True)
            w.game_mode = None
            w.actors[1].__dict__['get_actor_location'] = lambda: Point(5000, 0, 0)
            w.actors[2].set_editor_property('needs_power', True)
            w.add('AShipPowerPanel', 'Panel', Zones=w.tags('Zone.Technical'))
            w.repair('DamperA', 'Objective.Ventilation.DamperA', 'Zone.Quarter.Tech', 'Incident.Power')
            w.repair('NoObjective', 'Objective.Freezer.Start', 'Zone.Engine', objective=False)
            w.add('AShortcutDoor', 'Door')
            w.add('AShortcutDebris', 'Debris')
            w.add('AShortcutLadder', 'Ladder')
            w.add('APassageElevator', 'Lift', LinkTag=w.tag('Shortcut.Engine.FreightElevator'))
            w.add('ACreatureNestSite', 'Nest', (9000, 0, 0))
            w.add('ALootContainer', 'Locker', (9000, 0, 0), bUseZoneDistribution=True)
            w.add('AGrowthHeart', 'Heart')
            w.add('AGrowthBreach', 'Breach', tags=['Zone.Cargo'])
            w.add('AZeroGravityVolume', 'Float')
            w.add('AGravityGeneratorPanel', 'Generator')
            w.add('APlanetWeatherRig', 'Rig', PlanetTag='')
            w.add('ASabotageSite', 'Site')
            w.add('ASabotageSuspectCard', 'Card', SuspectId='Nobody')
            w.add('AStoryDocument', 'Page', FragmentId='nothing')
            w.add('AStoryDocument', 'File', FragmentId='g_minutes')
            w.add('AStoryDocument', 'Sheet', FragmentId='g_speech')
            w.add('AActor', 'Survivor', parts=[w.part('USurvivorComponent')])
            w.add('ASurvivorIntercom', 'DoorPhone')
            w.add('ACrewRescueDirector', 'Director')
            w.add('ACrewMomentSpot', 'Spot')
            w.add('AServiceDispenser', 'Machine')
            w.add('AShopKiosk', 'Shop')
            w.add('ASpiderDrone', 'Drone')
            w.add('AActor', 'Line', parts=[w.part('UMetroLineComponent')])
            w.add('AMetroStation', 'Station')
            w.add('AIntercomStation', 'Phone')
            w.add('ADispatchSupplyLocker', 'Ammo')
            w.add('AUpgradeWorkbench', 'Bench')
            w.add('AActor', 'Anchor', parts=[w.part('UOnboardingAnchorComponent')])
            w.add('AActor', 'Beast', parts=[w.part('UCreatureComponent')])
            w.add('ACreatureTerritoryVolume', 'Territory')
            w.add('ARecoveryPoint', 'Bed', bEnabled=False)
            w.add('AHidingSpot', 'Cupboard')
            w.add('AThrowableProp', 'SilentCan').get_editor_property('kind').set_editor_property('loudness', 0.0)
            w.add('AHydroponicControlPanel', 'Pumps')
            w.add('AHydroponicBed', 'Tray0', Zone=w.tag('Zone.Food.Hydroponics'))
            w.add('AHydroponicBed', 'Tray0Twin', Zone=w.tag('Zone.Food.Hydroponics'))
            w.add('AHydroponicBed', 'Tray9', Zone=w.tag('Zone.Cargo'), BedIndex=9)
        world, entries = check(broken, everything=True, select=[])
        for label, words in [
            ('Start', "n'apparaît pas"), ('Board', "s'éteint"), ('Panel', 'court-circuite'), ('Relay', 'Déchargé'), ('DamperA', 'il manque'),
            ('DamperA', 'Problem Tag doit'), ('NoObjective', 'Pas de composant Mission Objective'), ('NoObjective', 'Zone est Zone.Engine'),
            ('Door', 'Shortcut Tag est vide'), ('Door', 'Ni battant'), ('Debris', 'Pieces'), ('Ladder', "mesh d'échelle"), ('Lift', 'relais'),
            ('Nest', 'Sans zone'), ('Locker', 'Sans zone'), ('Heart', 'Sans zone'), ('Float', 'Area Tag'), ('Generator', 'Zones'),
            ('Rig', 'Planet'), ('Site', 'Zone est vide'), ('Card', 'Suspect Id'), ('Page', 'Fragment Id'), ('File', 'ne se pose pas'), ('Sheet', 'Pas de mesh'), ('Survivor', 'Definition'), ('DoorPhone', 'Relié'),
            ('Director', 'Roster'), ('Spot', 'Activity'), ('Machine', 'Profile'), ('Shop', 'Catalog'), ('Drone', 'poste'), ('Phone', 'Station Name'),
            ('Ammo', 'Item'), ('Bench', 'mesh'), ('Anchor', 'Anchor Tag'), ('Beast', 'Archetype'), ('Territory', 'Zone Tag'), ('Bed', 'corps'),
            ('SilentCan', 'sans bruit'), ('Pumps', 'Zone est vide'), ('Pumps', 'Pas de mesh'), ('Tray0', 'sans mesh'), ('Tray0Twin', 'Même Bed Index'), ('Tray9', "n'existe pas"), ('Tray9', 'Aucune serre'),
        ]:
            expect(has(entries, checker.WRONG, words, label), f'broken level: nothing about {label} ({words})')
        expect(has(entries, checker.LACKS, 'Game Mode'), 'broken level: nothing about the game mode')
        expect(not has(entries, checker.WRONG, 'Sans zone', 'Breach'), 'a zone given by an actor tag is not seen')
        expect(len(world.selected) > 25 and len({id(a) for a in world.selected}) == len(world.selected), 'selection of the actors to correct')
        expect(Descriptions.loaded, 'the actors of a partitioned level are not loaded')

        world, entries = check(lambda w: w.minimum(streams=True), fix_streaming=True)
        expect(not has(entries, checker.WRONG, 'Déchargé'), '--fix-streaming left an actor streamed')

        def care(zone):
            def build(w):
                w.minimum()
                asset = lambda path: env['load_asset']('/Game/30-Game_Settings/Data/' + path)
                w.add('ADispatchSupplyLocker', 'Medkits', Item=asset('Item/DA_Item_Medkit'))
                w.volume('AZoneVolume', 'Infirmary', at=(3000, 0, 0), ZoneTag=w.tag('Zone.Medbay'))
                w.add('AServiceDispenser', 'Pharmacy', (3000, 0, 0) if zone else (9000, 0, 0))
                w.actors[-1].get_editor_property('service').set_editor_property('profile', asset('Service/DA_Service_Pharmacy'))
            return build
        world, entries = check(care(True))
        expect(has(entries, checker.OK, 'Caisse de soins') and has(entries, checker.OK, 'Pharmacie'), 'medkits and pharmacy in place are not seen')
        expect(has(entries, checker.ABSENT, 'munitions'), 'a crate of medkits is taken for the one of ammo')
        world, entries = check(care(False))
        expect(has(entries, checker.WRONG, "Hors de l'infirmerie", 'Pharmacy'), 'a pharmacy outside the infirmary is not reported')
        world, entries = check(lambda w: w.minimum())
        expect(has(entries, checker.ABSENT, 'Caisse de soins') and has(entries, checker.ABSENT, 'Pharmacie'), 'missing medkits and pharmacy are not reported')

        # ---- The menu
        said = []
        unreal.EditorDialog = type('Dialog', (), {'show_message': staticmethod(lambda title, text, kind: said.append(text))})
        menu.add()
        menu.level(select=True)
        expect(len(said) == 1 and 'boucle' in said[0], f'menu: {said}')
        for command in [e[4] for e in menu.ENTRIES if not e[4].startswith('py:')]:
            compile(command, 'menu', 'exec')
    except Exception as exc:
        last = env['traceback'].extract_tb(exc.__traceback__)[-1]
        problems.append(f'setup tools: stopped by {type(exc).__name__}: {exc} ({last.filename.rsplit("/", 1)[-1]}:{last.lineno})')
        if quiet:
            env['traceback'].print_exc()
    finally:
        unreal.log, unreal.log_warning, unreal.log_error = say
        unreal.get_editor_subsystem = subsystem
    return problems
