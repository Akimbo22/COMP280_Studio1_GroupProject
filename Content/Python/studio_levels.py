"""Studio 1 editor-only navigation. Existing map package paths are intentionally preserved."""
import json
from pathlib import Path
import unreal

ROOT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
CATALOG = ROOT / "Tools/LevelCatalog.json"

def catalog():
    return json.loads(CATALOG.read_text(encoding="utf-8"))

def open_level(path):
    row = next((r for r in catalog() if r["path"] == path), None)
    if row is None or not (ROOT / row["file"]).is_file():
        unreal.log_error("Studio Levels: map file not found: " + path)
        return
    editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if editor.is_in_play_in_editor():
        unreal.log_warning("Studio Levels: stop Play In Editor before switching levels.")
        return
    # LevelEditorSubsystem.load_level does not save the outgoing world.
    # Never switch if any map or content package still has unsaved changes.
    utils = unreal.EditorLoadingAndSavingUtils
    if utils.get_dirty_map_packages() or utils.get_dirty_content_packages():
        unreal.log_warning("Studio Levels: save your changes (File > Save All), then choose the level again.")
        return
    if not editor.load_level(path):
        unreal.log_error("Studio Levels: engine could not load " + path + ". See Output Log.")
    else:
        unreal.log("Studio Levels: opened " + path)

def diagnose():
    rows = catalog()
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    # Force a synchronous scan rather than assuming the browser's current filters.
    registry.scan_paths_synchronous(["/Game"], True)
    results = []
    for row in rows:
        exists = (ROOT / row["file"]).is_file()
        data = registry.get_assets_by_package_name(row["path"])
        registered = any(str(a.asset_class_path.asset_name) == "World" for a in data)
        result = dict(row, on_disk=exists, registered_world=registered)
        results.append(result)
        msg = "Studio Levels: %s | file=%s | registered=%s" % (row["path"], exists, registered)
        if exists and registered:
            unreal.log(msg)
        else:
            unreal.log_warning(msg)
    report = ROOT / "Saved/Logs/Studio_LevelDiscovery.json"
    report.parent.mkdir(parents=True, exist_ok=True)
    report.write_text(json.dumps(results, indent=2), encoding="utf-8")
    unreal.log("Studio Levels: discovery report saved to " + str(report))

def install_menu():
    menus = unreal.ToolMenus.get()
    main = menus.extend_menu("LevelEditor.MainMenu")
    menu = main.add_sub_menu("LevelEditor.MainMenu", "StudioLevels", "StudioLevels", "Studio Levels", "Open existing project levels")
    for category, label in [("Primary levels", "Primary Game Levels"), ("Group levels", "Game Levels"), ("Dungeon levels", "Dungeon & Prototype Levels"), ("Supporting maps", "Supporting Maps")]:
        sub = menu.add_sub_menu("StudioLevels", "Levels", category.replace(" ", ""), label)
        for row in (r for r in catalog() if r["category"] == category):
            entry = unreal.ToolMenuEntry(name="Open_" + row["name"], type=unreal.MultiBlockType.MENU_ENTRY)
            entry.set_label(row["name"])
            entry.set_tool_tip(row["path"] + " (save your work before switching)")
            entry.set_string_command(unreal.ToolMenuStringCommandType.PYTHON, "", "import studio_levels; studio_levels.open_level(" + repr(row["path"]) + ")")
            sub.add_menu_entry("Maps", entry)
    entry = unreal.ToolMenuEntry(name="StudioLevelDiscovery", type=unreal.MultiBlockType.MENU_ENTRY)
    entry.set_label("Check All Level Assets")
    entry.set_string_command(unreal.ToolMenuStringCommandType.PYTHON, "", "import studio_levels; studio_levels.diagnose()")
    menu.add_menu_entry("Diagnostics", entry)
    menus.refresh_all_widgets()
