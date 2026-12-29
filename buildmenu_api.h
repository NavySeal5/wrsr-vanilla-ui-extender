// SPDX-License-Identifier: GPL-3.0-only
#pragma once
// Source compatibility for consumers of the original version 1 service.
#include "vanilla_ui_extender_api.h"
#define TSM_SERVICE_BUILDMENU TSM_SERVICE_VANILLA_UI_EXTENDER
#define TSM_BUILDMENU_VERSION TSM_VANILLA_UI_EXTENDER_VERSION
#define TsmBuildMenuApi TsmVanillaUIExtenderApi
#define TsmBuildMenuItem TsmVanillaUIExtenderItem
#define TsmBuildMenuChoice TsmVanillaUIExtenderChoice
