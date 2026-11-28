#ifndef DBUSMENU_H
#define DBUSMENU_H

#include <gtk/gtk.h>

typedef struct _DbusmenuGtkMenu DbusmenuGtkMenu;
DbusmenuGtkMenu* dbusmenu_gtkmenu_new (gchar *sDusName, gchar *sDbusObject);

#endif
