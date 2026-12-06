import importlib, sys
import stage0_builder.geom, stage0_builder.layout, stage0_builder.build
for m in (stage0_builder.geom, stage0_builder.layout, stage0_builder.build):
    importlib.reload(m)
import traceback
try:
    stage0_builder.build.run()
except Exception:
    import unreal
    unreal.log_error("[stage0] FAILED\n" + traceback.format_exc())
