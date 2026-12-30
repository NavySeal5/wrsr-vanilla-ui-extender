// Queries must work before the first registration. Never install a hook, read
// live game data or reserve shared space to check a service capability.
int getCapability(int key){
    switch(key){
    case VUE_FEATURE_CONSTRUCTION_ITEMS:
    case VUE_FEATURE_NATIVE_SECTIONS:
    case VUE_FEATURE_CUSTOM_CATEGORIES:
    case VUE_FEATURE_CHOICES:
    case VUE_FEATURE_CHOICE_COLUMNS:
    case VUE_FEATURE_REMEMBER_CHOICE:
    case VUE_FEATURE_ACTIVE_ICON:
    case VUE_FEATURE_DEFERRED_CLICKS:
    case VUE_FEATURE_HIDE_NATIVE:
    case VUE_FEATURE_HIDE_BUILDING_CHOICE:
    case VUE_FEATURE_REPUBLIC_RESET:
    case VUE_FEATURE_NATIVE_TOOL_QUERIES:
    case VUE_FEATURE_CONSTRUCTION_DRAW:
    case VUE_FEATURE_ROAD_SELECTION:
    case VUE_FEATURE_NATIVE_TOOL_ICONS:
    case VUE_FEATURE_NATIVE_CHOICE_EDITS:
    case VUE_FEATURE_MENU_RESULTS:
    case VUE_FEATURE_SIDEBAR_ACTIONS:
    case VUE_FEATURE_PLACE_ACTIONS:
    case VUE_FEATURE_PLACE_TABS:
    case VUE_FEATURE_MAIN_MENU_ACTIONS:
    case VUE_FEATURE_SPEED_BUTTONS:
    case VUE_FEATURE_BUILDING_SECTIONS:
    case VUE_FEATURE_BUILDING_PLACEMENT:
    case VUE_FEATURE_BUILDING_ACTIONS:
    case VUE_FEATURE_TEXTURES:
    case VUE_FEATURE_MAP_LAYERS:
    case VUE_FEATURE_PROBLEM_REPORTS:
    case VUE_FEATURE_ICON_PATHS:return 1;
    case VUE_LIMIT_CATEGORY_ITEMS:return maxCategoryItems;
    case VUE_LIMIT_CUSTOM_CATEGORIES:return int(std::size(registry.custom));
    case VUE_LIMIT_SHARED_BUTTONS:
    case VUE_LIMIT_SHARED_CHOICES:return VUE_NO_FIXED_LIMIT;
    case VUE_LIMIT_CHOICES_PER_BUTTON:return Registry::maxChoicesPerButton;
    case VUE_LIMIT_CHOICE_COLUMNS:return Registry::maxChoiceColumns;
    case VUE_LIMIT_CHOICE_ROWS:return Registry::maxChoiceRows;
    case VUE_LIMIT_NATIVE_GROUP_CHOICES:return nativeChoices::capacity;
    case VUE_LIMIT_HIDDEN_BUTTONS:return int(std::size(registry.hidden));
    case VUE_LIMIT_RESET_LISTENERS:return int(std::size(republic.listeners));
    case VUE_LIMIT_DRAW_LISTENERS:return int(std::size(nativeTools::listeners));
    case VUE_LIMIT_MENU_LISTENERS:return int(std::size(menuListeners.listeners));
    case VUE_LIMIT_TEXTURES:return canvas::textureLimit;
    case VUE_LIMIT_ICON_IDS:return icons::idLimit;
    case VUE_LIMIT_MAP_LAYERS:return int(std::size(mapLayer::layers));
    case VUE_LIMIT_PROBLEM_REPORTS:return problems::limit;
    case VUE_LIMIT_BUILDING_SECTIONS:return int(std::size(building::sections));
    case VUE_LIMIT_BUILDING_ACTIONS:return int(std::size(buildingActions::buttons));
    case VUE_LIMIT_SIDEBAR_ACTIONS:return int(std::size(sidebar.actions));
    case VUE_LIMIT_MAIN_MENU_ACTIONS:return int(std::size(mainActions.actions));
    case VUE_LIMIT_SPEED_BUTTONS:return int(std::size(topbar::row.buttons));
    case VUE_LIMIT_PANEL_ENTRIES:return Place::entryLimit(VUE_ECONOMY);
    case VUE_LIMIT_LINES_ENTRIES:return Place::entryLimit(VUE_LINES);
    case VUE_LIMIT_MINIMAP_ENTRIES:return Place::entryLimit(VUE_MINIMAP);
    case VUE_LIMIT_SETTINGS_ENTRIES:return Place::entryLimit(VUE_SETTINGS);
    default:return 0; // Includes retired capabilities.
    }
}
