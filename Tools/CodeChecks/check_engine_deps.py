#!/usr/bin/env python3
"""Engine and engine-plugin includes vs Build.cs (no Unreal needed).

Many link errors in cloud-written code come from an engine header used without its module in
Build.cs (UMG widgets, AIModule, Niagara, GameplayAbilities...). This script maps the engine
headers the project uses to their module and checks each project module lists it (directly, or
through a public dependency of a listed module). A public header needs it in
PublicDependencyModuleNames.

Engine modules are assumed visible through these always-present public chains:
Core, CoreUObject, Engine (Engine pulls in many: see ENGINE_PUBLIC).
Headers not in the table are ignored: add a line when a new engine header shows up.

Usage: python3 Tools/CodeChecks/check_engine_deps.py [repo root]
"""
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import json

ROOT = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', '..'))

# header (exact, or prefix ending with '/') -> module
TABLE = {
    # AI
    'AIController.h': 'AIModule', 'AITypes.h': 'AIModule', 'BehaviorTree/': 'AIModule',
    'EnvironmentQuery/': 'AIModule', 'Perception/': 'AIModule', 'Navigation/PathFollowingComponent.h': 'AIModule',
    'NavigationSystem.h': 'NavigationSystem', 'NavigationPath.h': 'NavigationSystem',
    # GAS
    'Abilities/': 'GameplayAbilities', 'AbilitySystemBlueprintLibrary.h': 'GameplayAbilities',
    'AbilitySystemComponent.h': 'GameplayAbilities', 'AbilitySystemGlobals.h': 'GameplayAbilities',
    'AbilitySystemInterface.h': 'GameplayAbilities', 'AttributeSet.h': 'GameplayAbilities',
    'GameplayEffect.h': 'GameplayAbilities', 'GameplayEffectExecutionCalculation.h': 'GameplayAbilities',
    'GameplayEffectExtension.h': 'GameplayAbilities', 'GameplayEffectTypes.h': 'GameplayAbilities',
    'GameplayModMagnitudeCalculation.h': 'GameplayAbilities',
    'GameplayTagContainer.h': 'GameplayTags', 'GameplayTagsManager.h': 'GameplayTags', 'NativeGameplayTags.h': 'GameplayTags',
    # UMG / Slate
    'Blueprint/UserWidget.h': 'UMG', 'Blueprint/WidgetTree.h': 'UMG', 'Blueprint/WidgetBlueprintLibrary.h': 'UMG',
    'Blueprint/WidgetLayoutLibrary.h': 'UMG', 'Components/WidgetComponent.h': 'UMG',
    'Brushes/': 'SlateCore', 'Fonts/': 'SlateCore', 'Rendering/DrawElements.h': 'SlateCore',
    'Rendering/RenderingCommon.h': 'SlateCore', 'Rendering/SlateRenderer.h': 'SlateCore', 'Styling/': 'SlateCore',
    'Widgets/SLeafWidget.h': 'SlateCore', 'Framework/Application/SlateApplication.h': 'Slate',
    # Input
    'EnhancedActionKeyMapping.h': 'EnhancedInput', 'EnhancedInputComponent.h': 'EnhancedInput',
    'EnhancedInputSubsystems.h': 'EnhancedInput', 'EnhancedPlayerInput.h': 'EnhancedInput',
    'InputAction.h': 'EnhancedInput', 'InputActionValue.h': 'EnhancedInput', 'InputMappingContext.h': 'EnhancedInput',
    'InputTriggers.h': 'EnhancedInput', 'InputCoreTypes.h': 'InputCore',
    # Others
    'Engine/DeveloperSettings.h': 'DeveloperSettings',
    'NiagaraComponent.h': 'Niagara', 'NiagaraFunctionLibrary.h': 'Niagara', 'NiagaraSystem.h': 'Niagara',
    'MotionWarpingComponent.h': 'MotionWarping', 'ContextualAnimSceneActorComponent.h': 'ContextualAnimation',
    'DaySequenceActor.h': 'DaySequence', 'IDaySequencePlayer.h': 'DaySequence',
    'Dom/': 'Json', 'Serialization/JsonReader.h': 'Json', 'Serialization/JsonSerializer.h': 'Json',
    'JsonObjectConverter.h': 'JsonUtilities',
    'AssetRegistry/': 'AssetRegistry', 'Interfaces/IPluginManager.h': 'Projects',
    'GlobalShader.h': 'RenderCore', 'ShaderCore.h': 'RenderCore', 'ShaderParameterStruct.h': 'RenderCore',
    'ShaderParameterUtils.h': 'RenderCore', 'RenderGraphBuilder.h': 'RenderCore', 'RenderGraphResources.h': 'RenderCore',
    'RenderGraphUtils.h': 'RenderCore',
    'RHI.h': 'RHI', 'RHICommandList.h': 'RHI', 'RHIResources.h': 'RHI', 'RHIGPUReadback.h': 'RHI', 'PipelineStateCache.h': 'RHI',
    'ProceduralMeshComponent.h': 'ProceduralMeshComponent',
    'CommonActivatableWidget.h': 'CommonUI',
}
UMG_COMPONENTS = {'Border', 'BorderSlot', 'Button', 'CanvasPanel', 'CanvasPanelSlot', 'HorizontalBox', 'HorizontalBoxSlot',
                  'Image', 'PanelWidget', 'ProgressBar', 'Spacer', 'TextBlock', 'VerticalBox', 'VerticalBoxSlot', 'Widget',
                  'Overlay', 'OverlaySlot', 'ScrollBox', 'SizeBox', 'WidgetSwitcher', 'RichTextBlock', 'EditableText',
                  'EditableTextBox', 'Slider', 'CheckBox', 'UniformGridPanel', 'UniformGridSlot', 'GridPanel', 'GridSlot',
                  'WrapBox', 'ListView', 'TileView', 'ScaleBox', 'NamedSlot', 'BackgroundBlur', 'RetainerBox', 'ComboBoxString'}

# Engine's own public dependencies: a module depending on Engine sees these headers too.
ENGINE_PUBLIC = {'Core', 'CoreUObject', 'Engine', 'InputCore', 'SlateCore', 'Slate', 'RenderCore', 'RHI', 'DeveloperSettings',
                 'Json', 'GameplayTags', 'NetCore', 'PhysicsCore', 'AudioExtensions', 'AudioMixerCore', 'Chaos', 'TypedElementFramework'}
# Public deps of engine-plugin modules that matter here (approximate, UE 5.x)
EXTERNAL_PUBLIC = {
    'GameplayAbilities': {'GameplayTags', 'GameplayTasks'},
    'AIModule': {'GameplayTasks', 'NavigationSystem', 'GameplayTags'},
    'UMG': {'Slate', 'SlateCore', 'InputCore', 'MovieScene', 'MovieSceneTracks'},
    'EnhancedInput': {'InputCore', 'Slate', 'SlateCore'},
    'Niagara': {'NiagaraCore', 'NiagaraShader'},
    'JsonUtilities': {'Json'},
}

def module_for(header):
    if header.startswith('Components/'):
        stem = header[len('Components/'):-2]
        if stem in UMG_COMPONENTS:
            return 'UMG'
    if header in TABLE:
        return TABLE[header]
    for k, v in TABLE.items():
        if k.endswith('/') and header.startswith(k):
            return v
    return None

def read(p):
    with open(p, 'rb') as f:
        return f.read().decode('utf-8-sig', errors='replace')

def strip(text):
    return re.sub(r'//[^\n]*', '', re.sub(r'/\*.*?\*/', '', text, flags=re.S))

modules = {}
for base in ('Plugins', 'Source'):
    for d, dn, fs in os.walk(os.path.join(ROOT, base)):
        dn[:] = [x for x in dn if x not in ('Binaries', 'Intermediate', 'Content', 'ThirdParty')]
        for fn in fs:
            if fn.endswith('.Build.cs'):
                t = strip(read(os.path.join(d, fn)))
                def deps(kind):
                    out = set()
                    for m in re.finditer(kind + r'\s*\.\s*AddRange\s*\(\s*new\s+string\s*\[\s*\]\s*\{(.*?)\}', t, re.S):
                        out |= set(re.findall(r'"([^"]+)"', m.group(1)))
                    for m in re.finditer(kind + r'\s*\.\s*Add\s*\(\s*"([^"]+)"', t):
                        out.add(m.group(1))
                    return out
                modules[fn[:-9]] = {'dir': d, 'public': deps('PublicDependencyModuleNames'), 'private': deps('PrivateDependencyModuleNames')}

def closure(start):
    seen, stack = set(), list(start)
    while stack:
        m = stack.pop()
        if m in seen:
            continue
        seen.add(m)
        if m in modules:
            stack.extend(modules[m]['public'])
        if m == 'Engine':
            stack.extend(ENGINE_PUBLIC)
        stack.extend(EXTERNAL_PUBLIC.get(m, ()))
    return seen

inc_re = re.compile(r'^\s*#\s*include\s*[<"]([^">]+)[">]', re.M)
problems = []
for name, m in modules.items():
    allv = closure(m['public'] | m['private'])
    pubv = closure(m['public'])
    for d, _, fs in os.walk(m['dir']):
        for fn in fs:
            if not fn.endswith(('.h', '.cpp')):
                continue
            full = os.path.join(d, fn)
            rel = os.path.relpath(full, m['dir']).replace(os.sep, '/')
            in_public = rel.startswith(('Public/', 'Classes/'))
            for inc in inc_re.findall(strip(read(full))):
                need = module_for(inc)
                if not need or need == name:
                    continue
                vis = pubv if in_public else allv
                if need not in vis:
                    where = 'PublicDependencyModuleNames' if in_public else 'dependencies'
                    problems.append(f'{name}: {rel} includes "{inc}" ({need}), missing in {where}')

for line in sorted(set(problems)):
    print(line)
print(f'{len(set(problems))} problem(s), {len(modules)} modules checked.')
sys.exit(1 if problems else 0)
