#!/usr/bin/env python3
"""Local variables and parameters that hide an inherited member.

Unreal builds with shadowed variables as errors ("declaration of 'Tags' hides class member"). MSVC also
counts the members of the base classes, private ones included; fake_compile.py (clang) only sees the
members of the class itself, so this check covers the inherited ones, project and engine (main classes).

Usage: python3 Tools/CodeChecks/check_shadow.py [repo root]
"""
import os, re, sys

os.chdir(os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', '..')))

# Members of the engine classes the project derives from.
ENGINE_MEMBERS = {
'AActor':'Owner Instigator Tags Children RootComponent InputComponent Role RemoteRole NetPriority Layers PrimaryActorTick ReplicatedMovement CustomTimeDilation CreationTime ParentComponent BlueprintCreatedComponents InstanceComponents OwnedComponents DefaultUpdateOverlapsMethodDuringLevelStreaming InitialLifeSpan AttachmentReplication NetDriverName ActorLabel PivotOffset InputPriority SpawnCollisionHandlingMethod bHidden bReplicates bNetStartup bCanBeDamaged OnActorHit OnDestroyed OnEndPlay OnTakeAnyDamage OnTakePointDamage OnTakeRadialDamage OnActorBeginOverlap OnActorEndOverlap',
'APawn':'PlayerState Controller PreviousController ControlInputVector LastHitBy AutoPossessAI AutoPossessPlayer AIControllerClass BaseEyeHeight BlendedReplayViewPitch LastControlInputVector',
'ACharacter':'Mesh CharacterMovement CapsuleComponent BasedMovement CrouchedEyeHeight JumpCurrentCount JumpMaxCount JumpKeyHoldTime JumpMaxHoldTime bIsCrouched bPressedJump',
'AController':'PlayerState Pawn Character ControlRotation StateName TransformComponent StartSpot',
'APlayerController':'Player PlayerCameraManager PlayerInput MyHUD ClickEventKeys CheatManager TargetViewRotation AcknowledgedPawn',
'AAIController':'Blackboard BrainComponent PerceptionComponent PathFollowingComponent ActionsComp',
'UActorComponent':'ComponentTags PrimaryComponentTick AssetUserData CreationMethod UCSSerializationIndex OwnerPrivate WorldPrivate bIsActive bRegistered bAutoActivate',
'USceneComponent':'RelativeLocation RelativeRotation RelativeScale3D ComponentVelocity Mobility Bounds AttachParent AttachChildren AttachSocketName DetailMode bVisible bHiddenInGame',
'UPrimitiveComponent':'BodyInstance LightingChannels MoveIgnoreActors MoveIgnoreComponents TranslucencySortPriority BoundsScale OverlappingComponents',
'UWidget':'Slot Visibility Cursor Navigation RenderTransform RenderOpacity Clipping ToolTipText ToolTipWidget bIsEnabled MyWidget FlowDirectionPreference PixelSnapping',
'UUserWidget':'ColorAndOpacity ForegroundColor Padding Priority WidgetTree InputComponent AnimationCallbacks Extensions NamedSlotBindings PlayerContext DesignTimeSize ActiveSequencePlayers bIsFocusable bStopAction',
'SWidget':'Cursor Clipping RenderOpacity Visibility','SCompoundWidget':'ChildSlot ContentScale ColorAndOpacity ForegroundColor',
'UBTNode':'NodeName TreeAsset ParentNode ExecutionIndex','UAnimInstance':'CurrentSkeleton RootMotionMode NotifyQueue ActiveAnimNotifyState',
'UCharacterMovementComponent':'Velocity GravityScale MaxStepHeight MovementMode CharacterOwner Acceleration','UMovementComponent':'Velocity UpdatedComponent','UGameInstance':'WorldContext LocalPlayers OnlineSession TimerManager',
}
ENGINE_PARENTS = {'ACharacter':'APawn','APawn':'AActor','AController':'AActor','APlayerController':'AController','AAIController':'AController','AGameModeBase':'AInfo','AInfo':'AActor','AGameMode':'AGameModeBase','USceneComponent':'UActorComponent','UPrimitiveComponent':'USceneComponent','UStaticMeshComponent':'UPrimitiveComponent','UBoxComponent':'UPrimitiveComponent','UShapeComponent':'UPrimitiveComponent','USphereComponent':'UPrimitiveComponent','UUserWidget':'UWidget','SCompoundWidget':'SWidget','ATriggerBox':'AActor','APlayerCameraManager':'AActor','ALight':'AActor','UTextRenderComponent':'UPrimitiveComponent','UWidgetComponent':'UPrimitiveComponent','UCameraComponent':'USceneComponent','USpringArmComponent':'USceneComponent','ACameraActor':'AActor','UMeshComponent':'UPrimitiveComponent','ADefaultPawn':'APawn','UBTTaskNode':'UBTNode','UBTService':'UBTNode','UBTDecorator':'UBTNode','UBTTask_BlackboardBase':'UBTNode','UCharacterMovementComponent':'UMovementComponent','UMovementComponent':'UActorComponent','AVolume':'AActor'}
def clean(s):
    """Text without comments nor string contents, same line numbers."""
    s=re.sub(r'/\*.*?\*/',lambda m:'\n'*m[0].count('\n'),s,flags=re.S)
    s=re.sub(r'//[^\n]*','',s)
    return re.sub(r'"(?:\\.|[^"\\\n])*"','""',s)
def match(s,i,o,c):
    """Index of the bracket closing the one at i."""
    d=0
    for j in range(i,len(s)):
        if s[j]==o:
            d+=1
        elif s[j]==c:
            d-=1
            if d==0:
                return j
    return len(s)
files=[os.path.join(b,f) for r in('Plugins','Source') for b,_,fs in os.walk(r) for f in fs if f.endswith(('.h','.cpp'))]
classes, src = {}, {}
for f in files:
    s=src[f]=clean(open(f,encoding='utf-8',errors='replace').read())
    for m in re.finditer(r'\b(?:class|struct)\s+(?:\w+_API\s+)?(\w+)\s*(?:final\s*)?(?::\s*([^;{(]*))?\{',s):
        e=match(s,m.end()-1,'{','}')
        body=s[m.end():e]
        flat, d = '', 0
        for ch in body:
            if ch=='{':
                d+=1
            if d==0:
                flat+=ch
            if ch=='}':
                d-=1
                flat+=';' if d==0 else ''
        mem=set()
        flat=re.sub(r'\b(UPROPERTY|UFUNCTION|UE_DEPRECATED|GENERATED_BODY|SLATE_\w+)\s*\([^()]*(?:\([^()]*(?:\([^()]*\)[^()]*)*\)[^()]*)*\)','',flat)
        for st in flat.split(';'):
            st=re.sub(r'\b(public|private|protected)\s*:','',st).strip()
            if '(' in st.split('=')[0] or not st or st.startswith(('using','typedef','friend','class ','struct ','enum','static constexpr')): continue
            n=re.match(r'[\w:<>,*&\s\[\]]+?[\s*&>](\w+)\s*(?:\[[^\]]*\])?\s*(?::\s*\d+)?\s*(?:=.*|\{.*)?$',st,re.S)
            if n: mem.add(n[1])
        b=re.findall(r'(?:public|protected|private)\s+([\w:]+)',m[2] or '')
        classes[m[1]]=(b, mem)
def inherited(c, own=False, seen=()):
    """Member name -> class declaring it, for the bases of c (and c itself when own)."""
    r={}
    if c in seen: return r
    if own and c in classes: r.update({x:c for x in classes[c][1]})
    if c in ENGINE_MEMBERS: r.update({x:c for x in ENGINE_MEMBERS[c].split()})
    for b in (classes[c][0] if c in classes else [ENGINE_PARENTS[c]] if c in ENGINE_PARENTS else []): r.update(inherited(b,True,seen+(c,)))
    return r
def declarations(t):
    return re.findall(r'(?:^|[;{}(,])\s*(?:const\s+|static\s+)*(?!return\b|else\b|delete\b|new\b|case\b|goto\b)([A-Za-z_][\w:]*(?:<[^;{}()]*>)?(?:\s*const)?\s*[*&]*)\s*(?<=[\s*&>])(\w+)\s*(?==[^=]|;|\{|:[^:]|,|\)|$|\()',t)
problems = []
for path, text in src.items():
    for m in re.finditer(r'(?:^|\n)[^\n;{}#]*?\b(\w+)::(~?\w+)\s*\(', text):
        hidden = inherited(m[1]) if m[1] in classes else {}
        if not hidden:
            continue
        end = match(text, m.end() - 1, '(', ')')
        brace, semi = text.find('{', end), text.find(';', end)
        if brace < 0 or 0 <= semi < brace:
            continue
        params = '(' + text[m.end():end] + ')'
        line = text.count('\n', 0, m.start()) + 2
        for kind, name in declarations(params) + declarations(text[brace:match(text, brace, '{', '}')]):
            if name in hidden and '&&' not in kind:
                problems.append(f'{path}:{line}: {m[1]}::{m[2]} declares {name}, which hides a member of {hidden[name]}')

for p in sorted(set(problems)):
    print(p)
print(f'{len(classes)} classes, {len(set(problems))} problem(s)')
sys.exit(1 if problems else 0)
