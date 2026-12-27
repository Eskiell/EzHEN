/* Copyright (C) 2025 LightningMods */
#pragma once

struct MonoImage;

/*
 * ReactButton uses invertedIconSource while focused.  Asset-path icons only
 * populate iconSource, so mirror EzHEN's source into both properties.
 * Shared by HomeUI top navigation and the Control Center extension host.
 */
void install_ez_icon_source_hook(MonoImage *react_pui);
