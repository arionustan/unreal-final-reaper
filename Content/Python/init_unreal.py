# Запускается автоматически при открытии проекта.
# Через несколько секунд после старта один раз "прогревает" анимации героя (Mixamo):
# открывает и закрывает их редакторы, чтобы движок подготовил сжатые данные анимаций.
# Без этого после перезапуска редактора Animation Blueprint героя иногда показывает T-позу.
import unreal

_state = {"t": 0.0, "done": False, "handle": None}

def _warm():
    eal = unreal.EditorAssetLibrary
    aes = unreal.get_editor_subsystem(unreal.AssetEditorSubsystem)
    paths = list(eal.list_assets("/Game/Reaper/Characters/Hero/Anims", True, False))
    paths.append("/Game/Reaper/Characters/Hero/Reaper_Idle_Anim")
    for p in paths:
        a = eal.load_asset(p)
        if isinstance(a, (unreal.AnimSequence, unreal.BlendSpace)):
            aes.open_editor_for_assets([a])
            aes.close_all_editors_for_asset(a)
    unreal.log("Reaper: hero animations warmed up")

def _tick(dt):
    _state["t"] += dt
    if _state["done"] or _state["t"] < 8.0:
        return
    _state["done"] = True
    try:
        _warm()
    except Exception as e:
        unreal.log_warning("Reaper warm-up failed: %s" % e)
    unreal.unregister_slate_post_tick_callback(_state["handle"])

_state["handle"] = unreal.register_slate_post_tick_callback(_tick)
