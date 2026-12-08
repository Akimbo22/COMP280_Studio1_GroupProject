# Editor-only menu; does not modify or load maps at startup.
try:
    import studio_levels
    studio_levels.install_menu()
except Exception as exc:
    import unreal
    unreal.log_warning("Studio Levels menu unavailable: " + str(exc))
