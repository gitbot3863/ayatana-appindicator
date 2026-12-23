#pragma once

#include <gtk/gtk.h>

G_BEGIN_DECLS

typedef struct _DbusmenuGtkMenu DbusmenuGtkMenu;
DbusmenuGtkMenu* dbusmenu_gtkmenu_new (gchar *sDusName, gchar *sDbusObject);

G_END_DECLS
