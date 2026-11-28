#include <glib.h>
#include <glib-object.h>
#include <gio/gio.h>
#include <gdk/gdk.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <gtk/gtk.h>
#include <atk/atk.h>

static gulong m_nDbusmenuGtkMenuOnMenuItemRealizedHandler1 = 0;
static gulong m_nDbusmenuGtkMenuOnMenuItemRealizedHandler2 = 0;
static gulong m_nDbusmenuGtkMenuOnRootChildAddedHandler = 0;
static gulong m_nDbusmenuGtkMenuOnRootChildMovedHandler = 0;
static gulong m_nDbusmenuGtkMenuOnRootChildRemovedHandler = 0;

typedef enum
{
    TEXT_DIRECTION_NONE,
    TEXT_DIRECTION_LTR,
    TEXT_DIRECTION_RTL
} TextDirection;

typedef enum
{
    MENU_STATUS_NORMAL,
    MENU_STATUS_NOTICE
} MenuStatus;

typedef enum
{
    MENU_ITEM_CHECK_TYPE_NONE,
    MENU_ITEM_CHECK_TYPE_CHECKBOX,
    MENU_ITEM_CHECK_TYPE_RADIO
} MenuItemCheckType;

typedef enum
{
    MENU_ITEM_STATE_UNCHECKED,
    MENU_ITEM_STATE_CHECKED,
    MENU_ITEM_STATE_INDETERMINATE
} MenuItemState;

typedef enum
{
    MENU_ITEM_DISPOSITION_NORMAL,
    MENU_ITEM_DISPOSITION_INFORMATIONAL,
    MENU_ITEM_DISPOSITION_WARNING,
    MENU_ITEM_DISPOSITION_ALERT
} MenuItemDisposition;

typedef enum
{
    MENU_ITEM_SIGNAL_PROPERTY_CHANGED,
    MENU_ITEM_SIGNAL_ITEM_ACTIVATED,
    MENU_ITEM_SIGNAL_CHILD_ADDED,
    MENU_ITEM_SIGNAL_CHILD_REMOVED,
    MENU_ITEM_SIGNAL_CHILD_MOVED,
    MENU_ITEM_SIGNAL_REALIZED,
    MENU_ITEM_SIGNAL_SHOW_TO_USER,
    MENU_ITEM_SIGNAL_ABOUT_TO_SHOW,
    MENU_ITEM_SIGNAL_EVENT,
    MENU_ITEM_LAST_SIGNAL
} MenuItemSignal;

typedef enum
{
    MENU_ITEM_PROPERTY_0,
    MENU_ITEM_PROPERTY_ID
} MenuItemProperty;

typedef enum
{
    MENU_CLIENT_PROPERTY_0,
    MENU_CLIENT_PROPERTY_DBUS_OBJECT,
    MENU_CLIENT_PROPERTY_DBUS_NAME,
    MENU_CLIENT_PROPERTY_STATUS,
    MENU_CLIENT_PROPERTY_TEXT_DIRECTION,
    MENU_CLIENT_PROPERTY_GROUP_EVENTS
} MenuClientProperty;

typedef enum
{
    MENU_CLIENT_SIGNAL_LAYOUT_UPDATED,
    MENU_CLIENT_SIGNAL_ROOT_CHANGED,
    MENU_CLIENT_SIGNAL_NEW_MENU_ITEM,
    MENU_CLIENT_SIGNAL_ITEM_ACTIVATE,
    MENU_CLIENT_SIGNAL_EVENT_RESULT,
    MENU_CLIENT_SIGNAL_ICON_THEME_DIRS,
    MENU_CLIENT_LAST_SIGNAL
} MenuClientSignal;

typedef enum
{
    MENU_CLIENT_ERROR_DISPOSAL,
    MENU_CLIENT_ERROR_ID_NOT_FOUND
} MenuClientError;

typedef enum
{
    GTK_MENU_PROPERTY_0,
    GTK_MENU_PROPERTY_DBUS_OBJECT,
    GTK_MENU_PROPERTY_DBUS_NAME
} GtkMenuProperty;

typedef struct
{
    GHashTable *dTypes;
} MenuDefaultsPrivate;

typedef struct
{
    GObject parent;
    MenuDefaultsPrivate *pPrivate;
} MenuDefaults;

typedef struct
{
    GObjectClass parent_class;
} MenuDefaultsClass;

typedef struct
{
    GVariantType *pType;
    GVariant *pValue;
} DefaultEntry;

typedef struct
{
    gint nId;
    GList *lChildren;
    GHashTable *dProperties;
    gboolean bRoot;
    gboolean bRealized;
    MenuDefaults *pDefaults;
    GObject *pParent;
} MenuItemPrivate;

typedef struct
{
    GObject parent;
    MenuItemPrivate *pPrivate;
} MenuItem;

typedef void (*MenuItemAboutToShowCallback) (MenuItem *pMenuItem, gpointer pUserData);
typedef GVariant* (*MenuItemBuildVariantCallback) (MenuItem *pMenuItem, gchar **lProperties);

typedef struct
{
    GObjectClass parent_class;
    void (*pPropertyChanged) (gchar *sProperty, GVariant *pValue);
    void (*pItemActivated) (guint nTimestamp);
    void (*pChildAdded) (MenuItem *pChild, guint nPosition);
    void (*pChildRemoved) (MenuItem *pChild);
    void (*pChildMoved) (MenuItem *pChild, guint nNewPosition, guint nOldPosition);
    void (*pRealized) (void);
    MenuItemBuildVariantCallback pBuildVariant;
    void (*pHandleEvent) (MenuItem *pMenuItem, const gchar *sName, GVariant *pVariant, guint nTimestamp);
    void (*pSendAboutToShow) (MenuItem *pMenuItem, MenuItemAboutToShowCallback pCallback, gpointer pCallbackData);
    void (*pShowToUser) (MenuItem *pMenuItem, guint nTimestamp, gpointer pCallbackData);
    gboolean (*pAboutToShow) (void);
    void (*pEvent) (const gchar *sName, GVariant *pValue, guint nTimestamp);
    void (*reserved1) (void);
    void (*reserved2) (void);
    void (*reserved3) (void);
    void (*reserved4) (void);
    void (*reserved5) (void);
} MenuItemClass;

typedef struct
{
    MenuItem *pMenuItem;
    gint nId;
} FindMenuItemByIdData;

typedef struct
{
    MenuItemCheckType eCheckType;
    MenuItemState eState;
    MenuItemDisposition eDisposition;
    gchar *sLabelText;
} GenericMenuItemPrivate;

typedef struct
{
    GtkCheckMenuItem parent;
    GenericMenuItemPrivate *pPrivate;
} GenericMenuItem;

typedef struct
{
    GtkCheckMenuItemClass parent_class;
} GenericMenuItemClass;

typedef struct
{
    MenuItem *pRoot;
    gchar *sDbusObject;
    gchar *sDbusName;
    GDBusConnection *pSessionBus;
    GCancellable *pSessionBusCancel;
    GDBusProxy *pMenuProxy;
    GCancellable *pMenuProxyCancel;
    GCancellable *pLayoutCall;
    GVariant *pLayoutProperties;
    gint nCurrentRevision;
    gint nMyRevision;
    guint nDbusProxy;
    GHashTable *dTypeHandlers;
    GArray *lDelayedProperties;
    GArray *lDelayedPropertyListeners;
    gint nDelayedIdle;
    TextDirection eTextDirection;
    MenuStatus eStatus;
    GStrv lIconDirectories;
    gboolean bGroulEventsVariant;
    guint nEventIdle;
    GQueue *lEventsToGo;
    guint nProcessAboutToShowIdle;
    GQueue *lAboutToShowQueue;
} MenuClientPrivate;

typedef struct
{
    GObject parent;
    MenuClientPrivate *pPrivate;
} MenuClient;

typedef struct
{
    GObjectClass parent_class;
    void (*pLayoutUpdated) (void);
    void (*pRootChanged) (MenuItem *pNewRoot);
    void (*pNewMenuItem) (MenuItem *pNewItem);
    void (*pItemActivate) (MenuItem *pItem, guint nTimestamp);
    void (*pEventResult) (MenuItem *pItem, gchar *sEvent, GVariant *pData, guint nTimestamp, GError *pError);
    void (*pIconThemeDirs) (MenuItem *pItem, gpointer lThemeDirectories, GError *pError);
    void (*reserved1) (void);
    void (*reserved2) (void);
    void (*reserved3) (void);
    void (*reserved4) (void);
    void (*reserved5) (void);
} MenuClientClass;

typedef gboolean (*MenuClientTypeHandler) (MenuItem *pNewItem, MenuItem *pParent, MenuClient *pClient, gpointer pUserData);
typedef void (*PropertiesCallbackFunc) (GVariant *dProperties, GError *pError, gpointer pUserData);

typedef struct
{
    MenuClient *pClient;
} ClientMenuItemPrivate;

typedef struct
{
    MenuItem parent;
    ClientMenuItemPrivate *pPrivate;
} ClientMenuItem;

typedef struct
{
    MenuItemClass parent_class;
} ClientMenuItemClass;

typedef struct
{
    MenuItem *pMenuItem;
    void (*pCallback) (MenuItem *pMenuItem, gpointer pUserData);
    gpointer pCallbackData;
} ClientMenuItemAboutToShow;

typedef struct
{
    MenuClient *pClient;
    MenuItem *pItem;
    MenuItem *pParent;
} NewItemPropertyData;

typedef struct
{
    gint nId;
    PropertiesCallbackFunc pCallback;
    gpointer pUserData;
    gboolean bReplied;
} PropertiesListener;

typedef struct
{
    gint nId;
    MenuClient *pClient;
    MenuItem *pMenuItem;
    gchar *sEvent;
    GVariant *pVariant;
    guint nTimestamp;
} EventData;

typedef struct
{
    MenuClient *pClient;
    MenuClientTypeHandler pCallback;
    GDestroyNotify pDestroyCallback;
    gpointer pUserData;
    gchar *sType;
} TypeHandler;

typedef struct
{
    MenuClient *pClient;
    GArray *lListeners;
} PropertiesCallback;

typedef struct
{
    gint nId;
    MenuClient *pClient;
    void (*pCallback) (gpointer pUserData);
    gpointer pCallbackData;
} ClientAboutToShow;

typedef struct
{
    GStrv lOldThemeDirectories;
    GtkAccelGroup *pAccelGroup;
} GtkMenuClientPrivate;

typedef struct
{
    MenuClient parent;
    GtkMenuClientPrivate *pPrivate;
} GtkMenuClient;

typedef struct
{
    MenuClientClass parent_class;
    void (*pRootChanged) (MenuItem *pNewRoot);
    void (*reserved1) (void);
    void (*reserved2) (void);
    void (*reserved3) (void);
    void (*reserved4) (void);
    void (*reserved5) (void);
    void (*reserved6) (void);
} GtkMenuClientClass;

typedef struct
{
    GtkMenuClient *pClient;
    MenuItem *pRoot;
    gchar *sDbusObject;
    gchar *sDbusName;
} DbusmenuGtkMenuPrivate;

typedef struct
{
    GtkMenu parent;
    DbusmenuGtkMenuPrivate *pPrivate;
} DbusmenuGtkMenu;

typedef struct
{
    GtkMenuClass parent_class;
    void (*reserved1) (void);
    void (*reserved2) (void);
    void (*reserved3) (void);
    void (*reserved4) (void);
    void (*reserved5) (void);
    void (*reserved6) (void);
} DbusmenuGtkMenuClass;

#define MENU_DEFAULTS_TYPE (menu_defaults_get_type ())
#define MENU_DEFAULTS(pObject) (G_TYPE_CHECK_INSTANCE_CAST ((pObject), MENU_DEFAULTS_TYPE, MenuDefaults))
#define IS_MENU_DEFAULTS(pObject) (G_TYPE_CHECK_INSTANCE_TYPE ((pObject), MENU_DEFAULTS_TYPE))

#define MENU_ITEM_TYPE (menu_item_get_type ())
#define MENU_ITEM(pObject) (G_TYPE_CHECK_INSTANCE_CAST ((pObject), MENU_ITEM_TYPE, MenuItem))
#define MENU_ITEM_CLASS(pClass) (G_TYPE_CHECK_CLASS_CAST ((pClass), MENU_ITEM_TYPE, MenuItemClass))
#define IS_MENU_ITEM(pObject) (G_TYPE_CHECK_INSTANCE_TYPE ((pObject), MENU_ITEM_TYPE))
#define MENU_ITEM_GET_CLASS(pObject) (G_TYPE_INSTANCE_GET_CLASS ((pObject), MENU_ITEM_TYPE, MenuItemClass))

#define MENU_CLIENT_TYPE (menu_client_get_type ())
#define MENU_CLIENT(pObject) (G_TYPE_CHECK_INSTANCE_CAST ((pObject), MENU_CLIENT_TYPE, MenuClient))
#define IS_MENU_CLIENT(pObject) (G_TYPE_CHECK_INSTANCE_TYPE ((pObject), MENU_CLIENT_TYPE))

#define CLIENT_MENU_ITEM_TYPE (client_menu_item_get_type ())
#define CLIENT_MENU_ITEM(pObject) (G_TYPE_CHECK_INSTANCE_CAST ((pObject), CLIENT_MENU_ITEM_TYPE, ClientMenuItem))

#define GENERIC_MENU_ITEM_TYPE (generic_menu_item_get_type ())
#define GENERIC_MENU_ITEM(pObject) (G_TYPE_CHECK_INSTANCE_CAST ((pObject), GENERIC_MENU_ITEM_TYPE, GenericMenuItem))
#define IS_GENERIC_MENU_ITEM(pObject) (G_TYPE_CHECK_INSTANCE_TYPE ((pObject), GENERIC_MENU_ITEM_TYPE))

#define GTK_MENU_CLIENT_TYPE (gtk_menu_client_get_type ())
#define GTK_MENU_CLIENT(pObject) (G_TYPE_CHECK_INSTANCE_CAST ((pObject), GTK_MENU_CLIENT_TYPE, GtkMenuClient))
#define IS_GTK_MENU_CLIENT(pObject) (G_TYPE_CHECK_INSTANCE_TYPE ((pObject), GTK_MENU_CLIENT_TYPE))

#define DBUSMENU_GTK_MENU_TYPE (dbusmenu_gtk_menu_get_type ())
#define DBUSMENU_GTK_MENU(pObject) (G_TYPE_CHECK_INSTANCE_CAST ((pObject), DBUSMENU_GTK_MENU_TYPE, DbusmenuGtkMenu))
#define IS_DBUSMENU_GTK_MENU(pObject) (G_TYPE_CHECK_INSTANCE_TYPE ((pObject), DBUSMENU_GTK_MENU_TYPE))

static GType menu_defaults_get_type (void);
static GType menu_item_get_type (void);
static GType generic_menu_item_get_type (void);
static GType menu_client_get_type (void);
static GType client_menu_item_get_type (void);
static GType gtk_menu_client_get_type (void);
static GType dbusmenu_gtk_menu_get_type (void);

G_DEFINE_TYPE_WITH_PRIVATE (MenuDefaults, menu_defaults, G_TYPE_OBJECT)
G_DEFINE_TYPE_WITH_PRIVATE (MenuItem, menu_item, G_TYPE_OBJECT)
G_DEFINE_TYPE_WITH_PRIVATE (GenericMenuItem, generic_menu_item, GTK_TYPE_CHECK_MENU_ITEM)
G_DEFINE_TYPE_WITH_PRIVATE (MenuClient, menu_client, G_TYPE_OBJECT)
G_DEFINE_TYPE_WITH_PRIVATE (ClientMenuItem, client_menu_item, MENU_ITEM_TYPE)
G_DEFINE_TYPE_WITH_PRIVATE (GtkMenuClient, gtk_menu_client, MENU_CLIENT_TYPE)
G_DEFINE_TYPE_WITH_PRIVATE (DbusmenuGtkMenu, dbusmenu_gtk_menu, GTK_TYPE_MENU)

static MenuDefaults *m_pDefaultMenuDefaults = NULL;
static void (*m_pParentDrawIndicator) (GtkCheckMenuItem *pCheckMenuItem, cairo_t *pContext) = NULL;
static void (*m_pParentMenuItemActivate) (GtkMenuItem *pMenuItem) = NULL;
static guint m_lMenuItemSignals[MENU_ITEM_LAST_SIGNAL] = {0};
static gint m_nNextMenuItemId = 1;
static guint m_lMenuClientSignals[MENU_CLIENT_LAST_SIGNAL] = {0};
static GDBusNodeInfo *m_pDbusMenuNodeInfo = NULL;
static GDBusInterfaceInfo *m_pDbusMenuInterfaceInfo = NULL;
static GHashTable *m_dThemeDirectories = NULL;

static GType textDirectionGetType (void)
{
    static GType nType = 0;

    if (G_UNLIKELY (nType == 0))
    {
        static const GEnumValue lValues[] =
        {
            {TEXT_DIRECTION_NONE, "DBUSMENU_TEXT_DIRECTION_NONE", "none"},
            {TEXT_DIRECTION_LTR, "DBUSMENU_TEXT_DIRECTION_LTR", "ltr"},
            {TEXT_DIRECTION_RTL, "DBUSMENU_TEXT_DIRECTION_RTL", "rtl"},
            {0, NULL, NULL}
        };

        nType = g_enum_register_static (g_intern_static_string ("DbusmenuTextDirection"), lValues);
    }

    return nType;
}

static TextDirection textDirectionGetValueFromNick (const gchar *sNick)
{
    GEnumClass *pClass = G_ENUM_CLASS (g_type_class_ref (textDirectionGetType ()));
    g_return_val_if_fail (pClass != NULL, 0);
    TextDirection eTextDirection = 0;
    GEnumValue *pEnumValue = g_enum_get_value_by_nick (pClass, sNick);

    if (pEnumValue != NULL)
    {
        eTextDirection = pEnumValue->value;
    }

    g_type_class_unref (pClass);

    return eTextDirection;
}

static GType menuStatusGetType (void)
{
    static GType nType = 0;

    if (G_UNLIKELY (nType == 0))
    {
        static const GEnumValue lValues[] =
        {
            {MENU_STATUS_NORMAL, "DBUSMENU_STATUS_NORMAL", "normal"},
            {MENU_STATUS_NOTICE, "DBUSMENU_STATUS_NOTICE", "notice"},
            {0, NULL, NULL}
        };

        nType = g_enum_register_static (g_intern_static_string ("DbusmenuStatus"), lValues);
    }

    return nType;
}

static MenuStatus menuStatusGetValueFromNick (const gchar *sNick)
{
    GEnumClass *pClass = G_ENUM_CLASS (g_type_class_ref (menuStatusGetType ()));
    g_return_val_if_fail (pClass != NULL, 0);
    MenuStatus eMenuStatus = 0;
    GEnumValue *pEnumValue = g_enum_get_value_by_nick (pClass, sNick);

    if (pEnumValue != NULL)
    {
        eMenuStatus = pEnumValue->value;
    }

    g_type_class_unref (pClass);

    return eMenuStatus;
}

static GType menuItemDispositionGetType (void)
{
    static GType nType = 0;

    if (G_UNLIKELY (nType == 0))
    {
        static const GEnumValue lValues[] =
        {
            {MENU_ITEM_DISPOSITION_NORMAL, "GENERICMENUITEM_DISPOSITION_NORMAL", "normal"},
            {MENU_ITEM_DISPOSITION_INFORMATIONAL, "GENERICMENUITEM_DISPOSITION_INFORMATIONAL", "informational"},
            {MENU_ITEM_DISPOSITION_WARNING, "GENERICMENUITEM_DISPOSITION_WARNING", "warning"},
            {MENU_ITEM_DISPOSITION_ALERT, "GENERICMENUITEM_DISPOSITION_ALERT", "alert"},
            {0, NULL, NULL}
        };

        const gchar *sStatic = g_intern_static_string ("GenericmenuitemDisposition");
        nType = g_enum_register_static (sStatic, lValues);
    }

    return nType;
}

static void menuDefaultsDispose (GObject *pObject)
{
    MenuDefaults *self = MENU_DEFAULTS (pObject);

    if (self->pPrivate->dTypes != NULL)
    {
        g_hash_table_destroy (self->pPrivate->dTypes);
        self->pPrivate->dTypes = NULL;
    }

    G_OBJECT_CLASS (menu_defaults_parent_class)->dispose (pObject);
}

static void menuDefaultsFinalize (GObject *pObject)
{
    G_OBJECT_CLASS (menu_defaults_parent_class)->finalize (pObject);
}

static void menu_defaults_class_init (MenuDefaultsClass *pClass)
{
    GObjectClass *pObjectClass = G_OBJECT_CLASS (pClass);
    pObjectClass->dispose = menuDefaultsDispose;
    pObjectClass->finalize = menuDefaultsFinalize;
}

static DefaultEntry* menuDefaultsCreateEntry (const GVariantType *pType, GVariant *pVariant)
{
    DefaultEntry *pDefaultEntry = g_new0 (DefaultEntry, 1);

    if (pType != NULL)
    {
        pDefaultEntry->pType = g_variant_type_copy (pType);
    }

    if (pVariant != NULL)
    {
        pDefaultEntry->pValue = pVariant;
        g_variant_ref_sink (pVariant);
    }

    return pDefaultEntry;
}

static void menuDefaultsDestroyEntry (gpointer pData)
{
    DefaultEntry *pDefaultEntry = (DefaultEntry *)pData;

    if (pDefaultEntry->pType != NULL)
    {
        g_variant_type_free (pDefaultEntry->pType);
        pDefaultEntry->pType = NULL;
    }

    if (pDefaultEntry->pValue != NULL)
    {
        g_variant_unref (pDefaultEntry->pValue);
        pDefaultEntry->pValue = NULL;
    }

    g_free (pDefaultEntry);
}

static void menuDefaultsSet (MenuDefaults *pDefaults, const gchar *sType, const gchar *sProperty, const GVariantType *pPropertyType, GVariant *pValue)
{
    g_return_if_fail (IS_MENU_DEFAULTS (pDefaults));
    g_return_if_fail (sProperty != NULL);
    g_return_if_fail (pPropertyType != NULL || pValue != NULL);

    if (sType == NULL)
    {
        sType = "standard";
    }

    GHashTable *dPropertyTable = (GHashTable*) g_hash_table_lookup (pDefaults->pPrivate->dTypes, sType);
    gchar *sDupProperty = g_strdup (sProperty);
    DefaultEntry *pEntry = menuDefaultsCreateEntry (pPropertyType, pValue);

    if (dPropertyTable == NULL)
    {
        dPropertyTable = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, menuDefaultsDestroyEntry);

        g_hash_table_insert (dPropertyTable, sDupProperty, pEntry);
        gchar *sDupType = g_strdup (sType);
        g_hash_table_insert (pDefaults->pPrivate->dTypes, sDupType, dPropertyTable);
    }
    else
    {
        g_hash_table_replace (dPropertyTable, sDupProperty, pEntry);
    }
}

static void menu_defaults_init (MenuDefaults *self)
{
    self->pPrivate = menu_defaults_get_instance_private (self);
    self->pPrivate->dTypes = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, (GDestroyNotify) g_hash_table_destroy);
    const gchar *sDefaultLabel = g_dgettext ("libdbusmenu", "Label Empty");
    GVariant *pDefaultLabel = g_variant_new_string (sDefaultLabel);
    menuDefaultsSet (self, "standard", "visible", G_VARIANT_TYPE_BOOLEAN, g_variant_new_boolean (TRUE));
    menuDefaultsSet (self, "standard", "enabled", G_VARIANT_TYPE_BOOLEAN, g_variant_new_boolean (TRUE));
    menuDefaultsSet (self, "standard", "label", G_VARIANT_TYPE_STRING, pDefaultLabel);
    menuDefaultsSet (self, "standard", "icon-name", G_VARIANT_TYPE_STRING, NULL);
    menuDefaultsSet (self, "standard", "icon-data", G_VARIANT_TYPE ("ay"), NULL);
    menuDefaultsSet (self, "standard", "toggle-type", G_VARIANT_TYPE_STRING, NULL);
    menuDefaultsSet (self, "standard", "toggle-state", G_VARIANT_TYPE_INT32, NULL);
    menuDefaultsSet (self, "standard", "shortcut", G_VARIANT_TYPE ("aas"), NULL);
    menuDefaultsSet (self, "standard", "children-display", G_VARIANT_TYPE_STRING, NULL);
    GVariant *pDisposition = g_variant_new_string ("normal");
    menuDefaultsSet (self, "standard", "disposition", G_VARIANT_TYPE_STRING, pDisposition);
    menuDefaultsSet (self, "standard", "accessible-desc",G_VARIANT_TYPE_STRING, NULL);
    GVariant *pVisible = g_variant_new_boolean (TRUE);
    menuDefaultsSet (self, "separator", "visible", G_VARIANT_TYPE_BOOLEAN, pVisible);
}

static GVariant* menuDefaultsGet (MenuDefaults *pDefaults, const gchar *sType, const gchar *sProperty)
{
    g_return_val_if_fail (IS_MENU_DEFAULTS (pDefaults), NULL);
    g_return_val_if_fail (sProperty != NULL, NULL);

    if (sType == NULL)
    {
        sType = "standard";
    }

    GHashTable *dPropertyTable = (GHashTable*) g_hash_table_lookup (pDefaults->pPrivate->dTypes, sType);

    if (dPropertyTable == NULL)
    {
        return NULL;
    }

    DefaultEntry *pDefaultEntry = (DefaultEntry*) g_hash_table_lookup (dPropertyTable, sProperty);

    if (pDefaultEntry == NULL)
    {
        return NULL;
    }

    return pDefaultEntry->pValue;
}

static void genericMenuItemDispose (GObject *pObject)
{
    G_OBJECT_CLASS (generic_menu_item_parent_class)->dispose (pObject);
}

static void genericMenuItemFinalize (GObject *pObject)
{
    GenericMenuItem *self = GENERIC_MENU_ITEM (pObject);
    g_free (self->pPrivate->sLabelText);
    G_OBJECT_CLASS (generic_menu_item_parent_class)->finalize (pObject);
}

static void genericMenuItemDrawIndicator (GtkCheckMenuItem *pCheckMenuItem, cairo_t *pContext)
{
    GenericMenuItem *self = GENERIC_MENU_ITEM (pCheckMenuItem);

    if (self->pPrivate->eCheckType != MENU_ITEM_CHECK_TYPE_NONE)
    {
        m_pParentDrawIndicator (pCheckMenuItem, pContext);
    }
}

static gboolean genericMenuItemLabelHasMnemonic (const gchar *sString, gboolean bPreviousUnderscore)
{
    if (sString == NULL || sString[0] == '\0')
    {
        return FALSE;
    }

    gunichar sChar = g_utf8_get_char (sString);

    if (sChar == '_')
    {
        const gchar *sNextChar = g_utf8_next_char (sString);
        return genericMenuItemLabelHasMnemonic (sNextChar, !bPreviousUnderscore);
    }
    else
    {
        if (bPreviousUnderscore)
        {
            return TRUE;
        }
        else
        {
            const gchar *sNextChar = g_utf8_next_char (sString);
            return genericMenuItemLabelHasMnemonic (sNextChar, FALSE);
        }
    }

    return FALSE;
}

static gchar* genericMenuItemSanitizeLabel (const gchar *sInputLabel)
{
    static GRegex *m_pUnderscoreRegex = NULL;
    g_return_val_if_fail (sInputLabel != NULL, NULL);

    if (m_pUnderscoreRegex == NULL)
    {
        m_pUnderscoreRegex = g_regex_new ("__", 0, 0, NULL);
    }

    gchar *sReplaced = g_regex_replace_literal (m_pUnderscoreRegex, sInputLabel, -1, 0, "_", 0, NULL);

    return sReplaced;
}

static void genericMenuItemSetLabel (GtkMenuItem *pGtkMenuItem, const gchar *sInputLabel)
{
    if (sInputLabel == NULL)
    {
        return;
    }

    GenericMenuItem *pItem = GENERIC_MENU_ITEM (pGtkMenuItem);

    if (sInputLabel != pItem->pPrivate->sLabelText)
    {
        g_free (pItem->pPrivate->sLabelText);
        pItem->pPrivate->sLabelText = g_strdup (sInputLabel);
    }

    gchar *sLocalLabel = NULL;

    switch (GENERIC_MENU_ITEM (pGtkMenuItem)->pPrivate->eDisposition)
    {
        case MENU_ITEM_DISPOSITION_NORMAL:
        {
            sLocalLabel = g_markup_escape_text (sInputLabel, -1);

            break;
        }
        case MENU_ITEM_DISPOSITION_INFORMATIONAL:
        case MENU_ITEM_DISPOSITION_WARNING:
        case MENU_ITEM_DISPOSITION_ALERT:
        {
            MenuItemDisposition eDisposition = GENERIC_MENU_ITEM (pGtkMenuItem)->pPrivate->eDisposition;
            const gchar *lColorNames[] = {NULL, "informational-color", "warning-color", "error-color"};
            const gchar *lDefaultColors[] = {NULL, "blue", "orange", "red"};
            GtkStyleContext *pContext = gtk_widget_get_style_context (GTK_WIDGET (pGtkMenuItem));
            GdkRGBA cColor;
            gboolean bColorFound = gtk_style_context_lookup_color (pContext, lColorNames[eDisposition], &cColor);
            gchar *sColor = NULL;

            if (bColorFound)
            {
                gint nRed = (gint) (cColor.red * 255);
                gint nGreen = (gint) (cColor.green * 255);
                gint nBlue = (gint) (cColor.blue * 255);
                sColor = g_strdup_printf ("rgb(%d, %d, %d)", nRed, nGreen, nBlue);
            }
            else
            {
                sColor = g_strdup (lDefaultColors[eDisposition]);
            }

            sLocalLabel = g_markup_printf_escaped ("<span fgcolor=\"%s\">%s</span>", sColor, sInputLabel);
            g_free (sColor);

            break;
        }
        default:
        {
            g_warn_if_reached ();

            break;
        }
    }

    GtkWidget *pChild = gtk_bin_get_child (GTK_BIN (pGtkMenuItem));
    GtkLabel *pLabelWidget = NULL;
    gboolean bSuppressUpdate = FALSE;

    if (pChild != NULL)
    {
        if (GTK_IS_LABEL (pChild))
        {
            pLabelWidget = GTK_LABEL (pChild);
        }
        else if (GTK_IS_BOX (pChild))
        {
            GList *lChildren = gtk_container_get_children (GTK_CONTAINER (pChild));

            for (GList *lChild = lChildren; lChild != NULL; lChild = lChild->next)
            {
                GtkWidget *pWidget = GTK_WIDGET (lChild->data);

                if (GTK_IS_LABEL (pWidget))
                {
                    pLabelWidget = GTK_LABEL (pWidget);
                }
            }

            g_list_free (lChildren);
        }
        else
        {
            gint nPadding = 0;
            gtk_widget_style_get (GTK_WIDGET (pGtkMenuItem), "toggle-spacing", &nPadding, NULL);
            GtkWidget *pHBox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, nPadding);
            g_object_ref (pChild);
            gtk_container_remove (GTK_CONTAINER (pGtkMenuItem), pChild);
            gtk_box_pack_start (GTK_BOX (pHBox), pChild, FALSE, FALSE, 0);
            gtk_container_add (GTK_CONTAINER (pGtkMenuItem), pHBox);
            gtk_widget_show (pHBox);
            g_object_unref (pChild);
            pChild = pHBox;
        }
    }

    if (pLabelWidget == NULL)
    {
        pLabelWidget = GTK_LABEL (gtk_accel_label_new (sLocalLabel));
        gtk_label_set_use_markup (GTK_LABEL (pLabelWidget), TRUE);
        gtk_widget_set_halign (GTK_WIDGET (pLabelWidget), GTK_ALIGN_START);
        gtk_widget_set_valign (GTK_WIDGET (pLabelWidget), GTK_ALIGN_CENTER);
        gtk_accel_label_set_accel_widget (GTK_ACCEL_LABEL (pLabelWidget), GTK_WIDGET (pGtkMenuItem));
        gboolean bMnemonic = genericMenuItemLabelHasMnemonic (sInputLabel, FALSE);

        if (bMnemonic)
        {
            gtk_label_set_use_underline (GTK_LABEL (pLabelWidget), TRUE);
            gtk_label_set_markup_with_mnemonic (pLabelWidget, sLocalLabel);
        }
        else
        {
            gchar *sSanitizedLabel = genericMenuItemSanitizeLabel (sLocalLabel);
            gtk_label_set_markup (pLabelWidget, sSanitizedLabel);
            g_free (sSanitizedLabel);
        }

        gtk_widget_show (GTK_WIDGET (pLabelWidget));

        if (pChild == NULL)
        {
            gtk_container_add (GTK_CONTAINER (pGtkMenuItem), GTK_WIDGET (pLabelWidget));
        }
        else
        {
            gtk_box_pack_end (GTK_BOX (pChild), GTK_WIDGET (pLabelWidget), TRUE, TRUE, 0);
        }
    }
    else
    {
        const gchar *sLabel = gtk_label_get_label (pLabelWidget);
        gint nComparison = g_strcmp0 (sLocalLabel, sLabel);

        if (!nComparison)
        {
            bSuppressUpdate = TRUE;
        }
        else
        {
            gboolean bMnemonic = genericMenuItemLabelHasMnemonic (sInputLabel, FALSE);

            if (bMnemonic)
            {
                gtk_label_set_use_underline (GTK_LABEL (pLabelWidget), TRUE);
                gtk_label_set_markup_with_mnemonic (pLabelWidget, sLocalLabel);
            }
            else
            {
                gchar *sSanitizedLabel = genericMenuItemSanitizeLabel (sLocalLabel);
                gtk_label_set_markup (pLabelWidget, sSanitizedLabel);
                g_free (sSanitizedLabel);
            }
        }
    }

    if (!bSuppressUpdate)
    {
        g_object_notify (G_OBJECT (pGtkMenuItem), "label");
    }

    if (sLocalLabel != NULL)
    {
        g_free (sLocalLabel);
        sLocalLabel = NULL;
    }
}

static const gchar* genericMenuItemGetLabel (GtkMenuItem *pGtkMenuItem)
{
    GenericMenuItem *pItem = GENERIC_MENU_ITEM (pGtkMenuItem);

    return pItem->pPrivate->sLabelText;
}

static void genericMenuItemActivate (GtkMenuItem *pGtkMenuItem G_GNUC_UNUSED)
{
    return;
}

static void generic_menu_item_class_init (GenericMenuItemClass *pClass)
{
    GObjectClass *pObjectClass = G_OBJECT_CLASS (pClass);
    pObjectClass->dispose = genericMenuItemDispose;
    pObjectClass->finalize = genericMenuItemFinalize;
    GtkWidgetClass *pWidgetClass = GTK_WIDGET_CLASS (pClass);
    gtk_widget_class_set_accessible_role (pWidgetClass, ATK_ROLE_MENU_ITEM);
    GtkCheckMenuItemClass *pCheckClass = GTK_CHECK_MENU_ITEM_CLASS (pClass);
    m_pParentDrawIndicator = pCheckClass->draw_indicator;
    pCheckClass->draw_indicator = genericMenuItemDrawIndicator;
    GtkMenuItemClass *pMenuItemClass = GTK_MENU_ITEM_CLASS (pClass);
    pMenuItemClass->set_label = genericMenuItemSetLabel;
    pMenuItemClass->get_label = genericMenuItemGetLabel;
    m_pParentMenuItemActivate = pMenuItemClass->activate;
    pMenuItemClass->activate = genericMenuItemActivate;
}

static void generic_menu_item_init (GenericMenuItem *self)
{
    self->pPrivate = generic_menu_item_get_instance_private (self);
    self->pPrivate->eCheckType = MENU_ITEM_CHECK_TYPE_NONE;
    self->pPrivate->eState = MENU_ITEM_STATE_UNCHECKED;
    self->pPrivate->eDisposition = MENU_ITEM_DISPOSITION_NORMAL;
    self->pPrivate->sLabelText = NULL;
}

static void transformStringToBoolean (const GValue *pInput, GValue *pOutput)
{
    const gchar *sString = g_value_get_string (pInput);
    gint nComparison1 = g_strcmp0 (sString, "TRUE");
    gint nComparison2 = g_strcmp0 (sString, "true");
    gint nComparison3 = g_strcmp0 (sString, "True");

    if (!nComparison1 || !nComparison2 || !nComparison3)
    {
        g_value_set_boolean (pOutput, TRUE);
    }
    else
    {
        g_value_set_boolean (pOutput, FALSE);
    }
}

static void transformStringToInteger (const GValue *pInput, GValue *pOutput)
{
    const gchar *sInput = g_value_get_string (pInput);
    gint nInput = atoi (sInput);
    g_value_set_int (pOutput, nInput);
}

static void menuItemDispose (GObject *pObject)
{
    MenuItemPrivate *pPrivate = MENU_ITEM (pObject)->pPrivate;
    GList *lChild = NULL;

    for (lChild = pPrivate->lChildren; lChild != NULL; lChild = g_list_next (lChild))
    {
        g_object_unref (G_OBJECT (lChild->data));
    }

    g_list_free (pPrivate->lChildren);
    pPrivate->lChildren = NULL;
    g_clear_object (&pPrivate->pDefaults);

    if (pPrivate->pParent != NULL)
    {
        g_object_remove_weak_pointer (pPrivate->pParent, (gpointer *)&pPrivate->pParent);
        pPrivate->pParent = NULL;
    }

    G_OBJECT_CLASS (menu_item_parent_class)->dispose (pObject);
}

static void menuItemFinalize (GObject *pObject)
{
    MenuItemPrivate *pPrivate = MENU_ITEM (pObject)->pPrivate;

    if (pPrivate->dProperties != NULL)
    {
        g_hash_table_destroy (pPrivate->dProperties);
        pPrivate->dProperties = NULL;
    }

    G_OBJECT_CLASS (menu_item_parent_class)->finalize (pObject);
}

static void menuItemSetProperty (GObject *pObject, guint nId, const GValue *pValue, GParamSpec *pSpec)
{
    MenuItemPrivate *pPrivate = MENU_ITEM (pObject)->pPrivate;

    switch (nId)
    {
        case MENU_ITEM_PROPERTY_ID:
        {
            pPrivate->nId = g_value_get_int (pValue);

            if (pPrivate->nId > m_nNextMenuItemId)
            {
                if (pPrivate->nId == G_MAXINT)
                {
                    m_nNextMenuItemId = 1;
                }
                else
                {
                    m_nNextMenuItemId = pPrivate->nId + 1;
                }
            }

            break;
        }
        default:
        {
            G_OBJECT_WARN_INVALID_PROPERTY_ID (pObject, nId, pSpec);

            break;
        }
    }
}

static gboolean menuItemIsRoot (MenuItem *pMenuItem)
{
    g_return_val_if_fail (IS_MENU_ITEM (pMenuItem), FALSE);

    return pMenuItem->pPrivate->bRoot;
}

static void menuItemGetPropertyValue (GObject *pObject, guint nId, GValue *pValue, GParamSpec *pSpec)
{
    MenuItemPrivate *pPrivate = MENU_ITEM (pObject)->pPrivate;

    switch (nId)
    {
        case MENU_ITEM_PROPERTY_ID:
        {

            if (pPrivate->nId == -1)
            {
                pPrivate->nId = m_nNextMenuItemId;

                if (m_nNextMenuItemId == G_MAXINT)
                {
                    m_nNextMenuItemId = 1;
                }
                else
                {
                    m_nNextMenuItemId += 1;
                }
            }

            if (menuItemIsRoot (MENU_ITEM (pObject)))
            {
                g_value_set_int (pValue, 0);
            }
            else
            {
                g_value_set_int (pValue, pPrivate->nId);
            }

            break;
        }
        default:
        {
            G_OBJECT_WARN_INVALID_PROPERTY_ID (pObject, nId, pSpec);

            break;
        }
    }
}

static void menuItemDefaultHandleEvent (MenuItem *pMenuItem, const gchar *sName, GVariant *pValue G_GNUC_UNUSED, guint nTimestamp)
{
    gint nComparison = g_strcmp0 (sName, "clicked");

    if (nComparison == 0)
    {
        g_signal_emit (G_OBJECT (pMenuItem), m_lMenuItemSignals[MENU_ITEM_SIGNAL_ITEM_ACTIVATED], 0, nTimestamp, TRUE);
    }
}

static GList* menuItemGetChildren (MenuItem *pMenuItem)
{
    g_return_val_if_fail (IS_MENU_ITEM (pMenuItem), NULL);

    return pMenuItem->pPrivate->lChildren;
}

static const gchar* menuItemGetTypeName (const MenuItem *pMenuItem)
{
    GVariant *pCurrentValue = (GVariant*) g_hash_table_lookup (pMenuItem->pPrivate->dProperties, "type");

    if (pCurrentValue != NULL)
    {
        const gchar *sValue = g_variant_get_string (pCurrentValue, NULL);

        return sValue;
    }

    return NULL;
}

static GVariant* menuItemGetPropertyVariant (const MenuItem *pMenuItem, const gchar *sProperty)
{
    g_return_val_if_fail (IS_MENU_ITEM (pMenuItem), NULL);
    g_return_val_if_fail (sProperty != NULL, NULL);
    GVariant *pCurrentValue = (GVariant*) g_hash_table_lookup (pMenuItem->pPrivate->dProperties, sProperty);

    if (pCurrentValue == NULL)
    {
        const gchar *sName = menuItemGetTypeName (pMenuItem);
        pCurrentValue = menuDefaultsGet (pMenuItem->pPrivate->pDefaults, sName, sProperty);
    }

    return pCurrentValue;
}

static const gchar* menuItemGetProperty (const MenuItem *pMenuItem, const gchar *sProperty)
{
    GVariant *pVariant = menuItemGetPropertyVariant (pMenuItem, sProperty);

    if (pVariant == NULL)
    {
        return NULL;
    }

    const GVariantType *pType = g_variant_get_type (pVariant);
    gboolean bEqual = g_variant_type_equal (pType, G_VARIANT_TYPE_STRING);

    if (!bEqual)
    {
        return NULL;
    }

    const gchar *sString = g_variant_get_string (pVariant, NULL);

    return sString;
}

static void menuItemDefaultSendAboutToShow (MenuItem *pMenuItem, void (*pCallback) (MenuItem *pMenuItem, gpointer pUserData), gpointer pCallbackData)
{
    g_return_if_fail (IS_MENU_ITEM (pMenuItem));
    GList *lChildren = menuItemGetChildren (pMenuItem);
    const gchar *sProperty = menuItemGetProperty (pMenuItem, "children-display");
    gint nComparison = g_strcmp0 ("submenu", sProperty);

    if (lChildren == NULL && nComparison != 0)
    {
        g_warning ("About to Show called on an item wihtout submenus.  We're ignoring it.");
    }
    else
    {
        gboolean bDummy;
        g_signal_emit (G_OBJECT (pMenuItem), m_lMenuItemSignals[MENU_ITEM_SIGNAL_ABOUT_TO_SHOW], 0, &bDummy);
    }

    if (pCallback != NULL)
    {
        pCallback (pMenuItem, pCallbackData);
    }
}

static void menu_item_class_init (MenuItemClass *pClass)
{
    GObjectClass *pObjectClass = G_OBJECT_CLASS (pClass);
    pObjectClass->dispose = menuItemDispose;
    pObjectClass->finalize = menuItemFinalize;
    pObjectClass->set_property = menuItemSetProperty;
    pObjectClass->get_property = menuItemGetPropertyValue;
    pClass->pHandleEvent = menuItemDefaultHandleEvent;
    pClass->pSendAboutToShow = menuItemDefaultSendAboutToShow;
    m_lMenuItemSignals[MENU_ITEM_SIGNAL_PROPERTY_CHANGED] = g_signal_new ("property-changed", G_TYPE_FROM_CLASS (pClass), G_SIGNAL_RUN_LAST, G_STRUCT_OFFSET (MenuItemClass, pPropertyChanged), NULL, NULL, g_cclosure_marshal_generic, G_TYPE_NONE, 2, G_TYPE_STRING, G_TYPE_VARIANT);
    m_lMenuItemSignals[MENU_ITEM_SIGNAL_ITEM_ACTIVATED] = g_signal_new ("item-activated", G_TYPE_FROM_CLASS (pClass), G_SIGNAL_RUN_LAST, G_STRUCT_OFFSET (MenuItemClass, pItemActivated), NULL, NULL, g_cclosure_marshal_generic, G_TYPE_NONE, 1, G_TYPE_UINT, G_TYPE_NONE);
    m_lMenuItemSignals[MENU_ITEM_SIGNAL_CHILD_ADDED] = g_signal_new ("child-added", G_TYPE_FROM_CLASS (pClass), G_SIGNAL_RUN_LAST, G_STRUCT_OFFSET (MenuItemClass, pChildAdded), NULL, NULL, g_cclosure_marshal_generic, G_TYPE_NONE, 2, G_TYPE_OBJECT, G_TYPE_UINT);
    m_lMenuItemSignals[MENU_ITEM_SIGNAL_CHILD_REMOVED] = g_signal_new ("child-removed", G_TYPE_FROM_CLASS (pClass), G_SIGNAL_RUN_LAST, G_STRUCT_OFFSET (MenuItemClass, pChildRemoved), NULL, NULL, g_cclosure_marshal_generic, G_TYPE_NONE, 1, G_TYPE_OBJECT);
    m_lMenuItemSignals[MENU_ITEM_SIGNAL_CHILD_MOVED] = g_signal_new ("child-moved", G_TYPE_FROM_CLASS (pClass), G_SIGNAL_RUN_LAST, G_STRUCT_OFFSET (MenuItemClass, pChildMoved), NULL, NULL, g_cclosure_marshal_generic, G_TYPE_NONE, 3, G_TYPE_OBJECT, G_TYPE_UINT, G_TYPE_UINT);
    m_lMenuItemSignals[MENU_ITEM_SIGNAL_REALIZED] = g_signal_new ("realized", G_TYPE_FROM_CLASS (pClass), G_SIGNAL_RUN_LAST, G_STRUCT_OFFSET (MenuItemClass, pRealized), NULL, NULL, g_cclosure_marshal_generic, G_TYPE_NONE, 0, G_TYPE_NONE);
    m_lMenuItemSignals[MENU_ITEM_SIGNAL_SHOW_TO_USER] = g_signal_new ("show-to-user", G_TYPE_FROM_CLASS (pClass), G_SIGNAL_RUN_LAST, G_STRUCT_OFFSET (MenuItemClass, pShowToUser), NULL, NULL, g_cclosure_marshal_VOID__UINT, G_TYPE_NONE, 1, G_TYPE_UINT, G_TYPE_NONE);
    m_lMenuItemSignals[MENU_ITEM_SIGNAL_ABOUT_TO_SHOW] = g_signal_new ("about-to-show", G_TYPE_FROM_CLASS (pClass), G_SIGNAL_RUN_LAST, G_STRUCT_OFFSET (MenuItemClass, pAboutToShow), NULL, NULL, g_cclosure_marshal_generic, G_TYPE_BOOLEAN, 0, G_TYPE_NONE);
    m_lMenuItemSignals[MENU_ITEM_SIGNAL_EVENT] = g_signal_new ("event", G_TYPE_FROM_CLASS (pClass), G_SIGNAL_RUN_LAST | G_SIGNAL_DETAILED, G_STRUCT_OFFSET (MenuItemClass, pEvent), g_signal_accumulator_true_handled, NULL, g_cclosure_marshal_generic, G_TYPE_BOOLEAN, 3, G_TYPE_STRING, G_TYPE_VARIANT, G_TYPE_UINT);
    GParamSpec *pSpec = g_param_spec_int ("id", "ID for the menu item", "This is a unique indentifier for the menu item.", -1, G_MAXINT, -1, G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);
    g_object_class_install_property (pObjectClass, MENU_ITEM_PROPERTY_ID, pSpec);
    gboolean bTransformableBoolean = g_value_type_transformable (G_TYPE_STRING, G_TYPE_BOOLEAN);

    if (!bTransformableBoolean)
    {
        g_value_register_transform_func (G_TYPE_STRING, G_TYPE_BOOLEAN, transformStringToBoolean);
    }

    gboolean bTransformableInt = g_value_type_transformable (G_TYPE_STRING, G_TYPE_INT);

    if (!bTransformableInt)
    {
        g_value_register_transform_func (G_TYPE_STRING, G_TYPE_INT, transformStringToInteger);
    }
}

static void menuItemVariantUnref (gpointer pData)
{
    g_variant_unref ((GVariant *)pData);
}

static void menu_item_init (MenuItem *self)
{
    self->pPrivate = menu_item_get_instance_private (self);
    self->pPrivate->nId = -1;
    self->pPrivate->lChildren = NULL;
    self->pPrivate->dProperties = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, menuItemVariantUnref);
    self->pPrivate->bRoot = FALSE;
    self->pPrivate->bRealized = FALSE;

    if (m_pDefaultMenuDefaults == NULL)
    {
        m_pDefaultMenuDefaults = MENU_DEFAULTS (g_object_new (MENU_DEFAULTS_TYPE, NULL));
        g_object_add_weak_pointer (G_OBJECT (m_pDefaultMenuDefaults), (gpointer*) &m_pDefaultMenuDefaults);
    }
    else
    {
        g_object_ref (m_pDefaultMenuDefaults);
    }

    self->pPrivate->pDefaults = m_pDefaultMenuDefaults;
}

static gint menuItemGetId (MenuItem *pMenuItem)
{
    g_return_val_if_fail (IS_MENU_ITEM (pMenuItem), -1);
    GValue cReturnValue = {0};
    g_value_init (&cReturnValue, G_TYPE_INT);
    g_object_get_property (G_OBJECT (pMenuItem), "id", &cReturnValue);
    gint nId = g_value_get_int (&cReturnValue);

    return nId;
}

static guint menuItemGetRealizedPosition (MenuItem *pMenuItem, MenuItem *pParent)
{
    g_return_val_if_fail (IS_MENU_ITEM (pMenuItem), 0);
    g_return_val_if_fail (IS_MENU_ITEM (pParent), 0);
    GList *lChildren = menuItemGetChildren (pParent);

    if (lChildren == NULL)
    {
        return 0;
    }

    guint nPosition = 0;

    for (; lChildren != NULL; lChildren = lChildren->next, nPosition++)
    {
        MenuItemPrivate *pChildPrivate = MENU_ITEM (lChildren->data)->pPrivate;
        gboolean bRealized = pChildPrivate->bRealized;

        if (!bRealized)
        {
            nPosition--;

            continue;
        }

        if (lChildren->data == pMenuItem)
        {
            break;
        }
    }

    if (lChildren == NULL)
    {
        return 0;
    }

    return nPosition;
}

static void menuItemFindByIdCallback (gpointer pMenuItemData, gpointer pUserData)
{
    MenuItem *pMenuItem = (MenuItem *)pMenuItemData;
    FindMenuItemByIdData *pFindData = (FindMenuItemByIdData *)pUserData;

    if (pFindData->pMenuItem != NULL)
    {
        return;
    }

    if (pFindData->nId == menuItemGetId (pMenuItem))
    {
        pFindData->pMenuItem = pMenuItem;

        return;
    }

    GList *lChildren = menuItemGetChildren (pMenuItem);
    g_list_foreach (lChildren, menuItemFindByIdCallback, pUserData);
}

static MenuItem* menuItemFindById (MenuItem *pMenuItem, gint nId)
{
    g_return_val_if_fail (IS_MENU_ITEM (pMenuItem), NULL);

    if (nId == 0)
    {
        if (menuItemIsRoot (pMenuItem) == FALSE)
        {
            g_warning ("Getting a menuitem with id zero, but it's not set as root.");
        }

        return pMenuItem;
    }

    FindMenuItemByIdData cFindData =
    {
        .pMenuItem=NULL, .nId=nId
    };

    menuItemFindByIdCallback (pMenuItem, &cFindData);

    return cFindData.pMenuItem;
}

static MenuItem* menuItemGetParent (MenuItem *pMenuItem)
{
    g_return_val_if_fail (IS_MENU_ITEM (pMenuItem), NULL);

    return MENU_ITEM (pMenuItem->pPrivate->pParent);
}

static gboolean menuItemSetPropertyVariant (MenuItem *pMenuItem, const gchar *sProperty, GVariant *pValue)
{
    g_return_val_if_fail (IS_MENU_ITEM (pMenuItem), FALSE);
    g_return_val_if_fail (sProperty != NULL, FALSE);
    g_return_val_if_fail (g_utf8_validate (sProperty, -1, NULL), FALSE);
    GVariant *pDefaultValue = NULL;

    const gchar *sType = menuItemGetTypeName (pMenuItem);

    if (pValue != NULL)
    {
        const gchar *sDefaultTypeName = sType;

        if (sDefaultTypeName == NULL)
        {
            sDefaultTypeName = "standard";
        }

        GHashTable *dDefaultProperties = g_hash_table_lookup (pMenuItem->pPrivate->pDefaults->pPrivate->dTypes, sDefaultTypeName);
        DefaultEntry *pDefaultEntry = NULL;

        if (dDefaultProperties != NULL)
        {
            pDefaultEntry = g_hash_table_lookup (dDefaultProperties, sProperty);
        }

        GVariantType *pDefaultType = NULL;

        if (pDefaultEntry != NULL)
        {
            pDefaultType = pDefaultEntry->pType;
        }

        if (pDefaultType != NULL)
        {
            gboolean bType = g_variant_is_of_type (pValue, pDefaultType);

            if (!bType)
            {
                g_warning ("Setting menuitem property '%s' with value of type '%s' when expecting '%s'", sProperty, g_variant_get_type_string (pValue), g_variant_type_peek_string (pDefaultType));
            }
        }
    }

    pDefaultValue = menuDefaultsGet (pMenuItem->pPrivate->pDefaults, sType, sProperty);

    if (pDefaultValue != NULL && pValue != NULL)
    {
        gboolean bEqual = g_variant_equal (pDefaultValue, pValue);

        if (bEqual)
        {
            g_variant_ref_sink (pValue);
            g_variant_unref (pValue);
            pValue = NULL;
        }
    }

    gboolean bReplaced = FALSE;
    gboolean bRemove = FALSE;
    gchar *pHashKey = NULL;
    GVariant *pHashVariant = NULL;
    gboolean bInHash = g_hash_table_lookup_extended (pMenuItem->pPrivate->dProperties, sProperty, (gpointer*) &pHashKey, (gpointer*) &pHashVariant);

    if (bInHash && pHashVariant == NULL)
    {
        g_warning ("The property '%s' is in the hash with a NULL variant", sProperty);
        bInHash = FALSE;
    }

    if (pValue != NULL)
    {
        gboolean bEqual = FALSE;

        if (bInHash && pHashVariant != NULL)
        {
            bEqual = g_variant_equal (pHashVariant, pValue);
        }

        if (!bInHash || !bEqual)
        {
            bReplaced = TRUE;
        }

        gchar *sPropertyCopy = g_strdup (sProperty);
        g_variant_ref_sink (pValue);
        g_hash_table_insert (pMenuItem->pPrivate->dProperties, sPropertyCopy, pValue);
    }
    else
    {
        if (bInHash)
        {
            bRemove = TRUE;
            bReplaced = TRUE;
            g_hash_table_steal (pMenuItem->pPrivate->dProperties, sProperty);
        }
    }

    if (bReplaced)
    {
        GVariant *pSignalValue = pValue;

        if (pSignalValue == NULL)
        {
            pSignalValue = pDefaultValue;
        }

        g_signal_emit (G_OBJECT (pMenuItem), m_lMenuItemSignals[MENU_ITEM_SIGNAL_PROPERTY_CHANGED], 0, sProperty, pSignalValue, TRUE);
    }

    if (bRemove)
    {
        g_free (pHashKey);
        g_variant_unref (pHashVariant);
    }

    return TRUE;
}

static gboolean menuItemGetBooleanProperty (const MenuItem *pMenuItem, const gchar *sProperty)
{
    GVariant *pVariant = menuItemGetPropertyVariant (pMenuItem, sProperty);

    if (pVariant == NULL)
    {
        return FALSE;
    }

    gboolean bEqual = g_variant_type_equal (g_variant_get_type (pVariant), G_VARIANT_TYPE_BOOLEAN);

    if (bEqual)
    {
        gboolean bValue = g_variant_get_boolean (pVariant);

        return bValue;
    }

    bEqual = g_variant_type_equal (g_variant_get_type (pVariant), G_VARIANT_TYPE_STRING);

    if (bEqual)
    {
        const gchar *sString = g_variant_get_string (pVariant, NULL);
        gint nComparison1 = g_strcmp0 (sString, "TRUE");
        gint nComparison2 = g_strcmp0 (sString, "true");
        gint nComparison3 = g_strcmp0 (sString, "True");

        if (!nComparison1 || !nComparison2 || !nComparison3)
        {
            return TRUE;
        }
        else
        {
            return FALSE;
        }
    }

    g_warning ("Property '%s' has been requested as an boolean but is not one.", sProperty);

    return FALSE;
}

static gboolean menuItemHasProperty (const MenuItem *pMenuItem, const gchar *sProperty)
{
    g_return_val_if_fail (IS_MENU_ITEM (pMenuItem), FALSE);
    g_return_val_if_fail (sProperty != NULL, FALSE);
    gpointer pValue = g_hash_table_lookup (pMenuItem->pPrivate->dProperties, sProperty);

    return pValue != NULL;
}

static void menuItemRemoveProperty (MenuItem *pMenuItem, const gchar *sProperty)
{
    g_return_if_fail (IS_MENU_ITEM (pMenuItem));
    g_return_if_fail (sProperty != NULL);
    menuItemSetPropertyVariant (pMenuItem, sProperty, NULL);
}

static void menuItemSetRoot (MenuItem *pMenuItem, gboolean bRoot)
{
    g_return_if_fail (IS_MENU_ITEM (pMenuItem));
    pMenuItem->pPrivate->bRoot = bRoot;
}

static void menuItemForeach (MenuItem *pMenuItem, void (*pFunction) (MenuItem *pMenuItem, gpointer pData), gpointer pData)
{
    g_return_if_fail (IS_MENU_ITEM (pMenuItem));
    g_return_if_fail (pFunction != NULL);
    pFunction (pMenuItem, pData);
    GList *lChildren = menuItemGetChildren (pMenuItem);

    while (lChildren != NULL)
    {
        MenuItem *pChild = MENU_ITEM (lChildren->data);
        menuItemForeach (pChild, pFunction, pData);
        lChildren = lChildren->next;
    }
}

static void menuItemHandleEvent (MenuItem *pMenuItem, const gchar *sName, GVariant *pVariant, guint nTimestamp)
{
    g_return_if_fail (IS_MENU_ITEM (pMenuItem));
    MenuItemClass *pClass = MENU_ITEM_GET_CLASS (pMenuItem);
    gboolean bHandled = FALSE;

    if (pVariant == NULL)
    {
        pVariant = g_variant_new_int32 (0);
    }

    g_variant_ref_sink (pVariant);
    GQuark cQuark = g_quark_from_string (sName);
    g_signal_emit (G_OBJECT (pMenuItem), m_lMenuItemSignals[MENU_ITEM_SIGNAL_EVENT], cQuark, sName, pVariant, nTimestamp, &bHandled);

    if (!bHandled && pClass->pHandleEvent != NULL)
    {
        pClass->pHandleEvent (pMenuItem, sName, pVariant, nTimestamp);
    }

    g_variant_unref (pVariant);
}

static void menuItemSendAboutToShow (MenuItem *pMenuItem, void (*pCallback) (MenuItem *pMenuItem, gpointer pUserData), gpointer pCallbackData)
{
    g_return_if_fail (IS_MENU_ITEM (pMenuItem));
    MenuItemClass *pClass = MENU_ITEM_GET_CLASS (pMenuItem);

    if (pClass != NULL && pClass->pSendAboutToShow != NULL)
    {
        pClass->pSendAboutToShow (pMenuItem, pCallback, pCallbackData);
    }
    else if (pCallback != NULL)
    {
        pCallback (pMenuItem, pCallbackData);
    }
}

static void clientMenuItemDispose (GObject *pObject)
{
    G_OBJECT_CLASS (client_menu_item_parent_class)->dispose (pObject);
}

static void clientMenuItemFinalize (GObject *pObject)
{
    G_OBJECT_CLASS (client_menu_item_parent_class)->finalize (pObject);
}

static void clientMenuItemAboutToShowCallback (gpointer pUserData)
{
    ClientMenuItemAboutToShow *pData = (ClientMenuItemAboutToShow *)pUserData;
    pData->pCallback (pData->pMenuItem, pData->pCallbackData);
    g_object_unref (pData->pMenuItem);
    g_free (pUserData);
}

static GQuark menuClientErrorDomain (void)
{
    static GQuark nErrorDomain = 0;

    if (nErrorDomain == 0)
    {
        nErrorDomain = g_quark_from_static_string (G_LOG_DOMAIN "-CLIENT");
    }

    return nErrorDomain;
}

static PropertiesListener* menuClientFindPropertiesListener (GArray *lListeners, guint nIndex, gint nId)
{
    if (nIndex >= lListeners->len)
    {
        return NULL;
    }

    PropertiesListener *pListener = &g_array_index (lListeners, PropertiesListener, nIndex);

    if (pListener->nId == nId)
    {
        return pListener;
    }

    pListener = menuClientFindPropertiesListener (lListeners, nIndex + 1, nId);

    return pListener;
}

static void menuClientOnPropertiesReceived (GObject *pObject, GAsyncResult *pResult, gpointer pUserData)
{
    PropertiesCallback *pCallbackData = (PropertiesCallback*) pUserData;
    GError *pError = NULL;
    GVariant *pParameters = g_dbus_proxy_call_finish (G_DBUS_PROXY (pObject), pResult, &pError);

    if (pError != NULL)
    {
        g_warning ("Group Properties error: %s", pError->message);

        for (guint nIndex = 0; nIndex < pCallbackData->lListeners->len; nIndex++)
        {
            PropertiesListener *pListener = &g_array_index (pCallbackData->lListeners, PropertiesListener, nIndex);
            pListener->pCallback (NULL, pError, pListener->pUserData);
        }

        g_error_free (pError);
    }

    if (pError == NULL)
    {
        GVariant *pParent = g_variant_get_child_value (pParameters, 0);
        GVariantIter cIterator;
        g_variant_iter_init (&cIterator, pParent);
        GVariant *pChild = NULL;

        while ((pChild = g_variant_iter_next_value (&cIterator)) != NULL)
        {
            gint nComparison = g_strcmp0 (g_variant_get_type_string (pChild), "(ia{sv})");

            if (nComparison != 0)
            {
                const gchar *sString = g_variant_get_type_string (pChild);
                g_warning ("Properties return signature is not '(ia{sv})' it is '%s'", sString);
                g_variant_unref (pChild);

                continue;
            }

            GVariant *pIdVariant = g_variant_get_child_value (pChild, 0);
            gint nId = g_variant_get_int32 (pIdVariant);
            g_variant_unref (pIdVariant);
            GVariant *dProperties = g_variant_get_child_value (pChild, 1);
            PropertiesListener *pListener = menuClientFindPropertiesListener (pCallbackData->lListeners, 0, nId);

            if (pListener == NULL)
            {
                g_warning ("Unable to find listener for ID %d", nId);
                g_variant_unref (dProperties);
                g_variant_unref (pChild);

                continue;
            }

            if (!pListener->bReplied)
            {
                pListener->pCallback (dProperties, NULL, pListener->pUserData);
                pListener->bReplied = TRUE;
            }
            else
            {
                g_warning ("Odd, we've already replied to the listener on ID %d", nId);
            }

            g_variant_unref (dProperties);
            g_variant_unref (pChild);
        }

        g_variant_unref (pParent);
        g_variant_unref (pParameters);
    }

    if (pError == NULL && pCallbackData->lListeners->len > 0)
    {
        GError *pLocalError = NULL;

        for (guint nIndex = 0; nIndex < pCallbackData->lListeners->len; nIndex++)
        {
            PropertiesListener *pListener = &g_array_index (pCallbackData->lListeners, PropertiesListener, nIndex);

            if (!pListener->bReplied)
            {
                g_debug ("Generating properties error for: %d", pListener->nId);

                if (pLocalError == NULL)
                {
                    g_set_error_literal (&pLocalError, menuClientErrorDomain (), 0, "Error getting properties for ID");
                }

                pListener->pCallback (NULL, pLocalError, pListener->pUserData);
            }
        }

        if (pLocalError != NULL)
        {
            g_error_free (pLocalError);
        }
    }

    g_array_free (pCallbackData->lListeners, TRUE);
    g_object_unref (pCallbackData->pClient);
    g_free (pUserData);
}

static gboolean menuClientGetPropertiesIdle (gpointer pUserData)
{
    PropertiesCallback *pCallbackData = NULL;
    MenuClientPrivate *pPrivate = MENU_CLIENT (pUserData)->pPrivate;
    g_return_val_if_fail (pPrivate->pMenuProxy != NULL, TRUE);

    if (pPrivate->lDelayedPropertyListeners->len == 0)
    {
        g_warning ("Odd, idle func got no listeners.");

        return FALSE;
    }

    GVariantBuilder cBuilder;
    g_variant_builder_init (&cBuilder, G_VARIANT_TYPE_ARRAY);

    for (guint nIndex = 0; nIndex < pPrivate->lDelayedPropertyListeners->len; nIndex++)
    {
        PropertiesListener cListener = g_array_index (pPrivate->lDelayedPropertyListeners, PropertiesListener, nIndex);
        g_variant_builder_add (&cBuilder, "i", cListener.nId);
    }

    GVariant *pVariantIds = g_variant_builder_end (&cBuilder);
    GVariantType *pType = g_variant_type_new ("as");
    g_variant_builder_init (&cBuilder, pType);
    g_variant_type_free (pType);
    GVariant *pVariantProperties = g_variant_builder_end (&cBuilder);
    g_variant_builder_init (&cBuilder, G_VARIANT_TYPE_TUPLE);
    g_variant_builder_add_value (&cBuilder, pVariantIds);
    g_variant_builder_add_value (&cBuilder, pVariantProperties);
    GVariant *pVariantParameters = g_variant_builder_end (&cBuilder);
    pCallbackData = g_new (PropertiesCallback, 1);
    pCallbackData->lListeners = pPrivate->lDelayedPropertyListeners;
    pCallbackData->pClient = MENU_CLIENT (pUserData);
    g_object_ref (G_OBJECT (pUserData));
    g_dbus_proxy_call (pPrivate->pMenuProxy, "GetGroupProperties", pVariantParameters, G_DBUS_CALL_FLAGS_NONE, -1, NULL, menuClientOnPropertiesReceived, pCallbackData);
    gchar **lDataRegion = (gchar**) g_array_free (pPrivate->lDelayedProperties, FALSE);

    if (lDataRegion != NULL)
    {
        g_strfreev (lDataRegion);
    }

    pPrivate->lDelayedProperties = g_array_new (TRUE, FALSE, sizeof (gchar *));
    pPrivate->lDelayedPropertyListeners = g_array_new (FALSE, FALSE, sizeof (PropertiesListener));
    pPrivate->nDelayedIdle = 0;

    return FALSE;
}

static void menuClientFlushPendingProperties (MenuClient *pClient)
{
    MenuClientPrivate *pPrivate = pClient->pPrivate;

    if (pPrivate->nDelayedIdle == 0)
    {
        return;
    }

    g_source_remove (pPrivate->nDelayedIdle);
    pPrivate->nDelayedIdle = 0;
    menuClientGetPropertiesIdle (pClient);
}

static void menuClientGetMenuItemProperties (MenuClient *pClient, gint nId, const gchar **lProperties, PropertiesCallbackFunc pCallback, gpointer pUserData)
{
    if (menuClientFindPropertiesListener (pClient->pPrivate->lDelayedPropertyListeners, 0, nId) != NULL)
    {
        g_warning ("Asking for properties from same ID twice: %d", nId);
        GError *pLocalError = NULL;
        g_set_error_literal (&pLocalError, menuClientErrorDomain (), 0, "ID already queued");
        pCallback (NULL, pLocalError, pUserData);
        g_error_free (pLocalError);

        return;
    }

    if (lProperties == NULL || lProperties[0] == NULL)
    {
        if (pClient->pPrivate->lDelayedProperties->len != 0)
        {
            gchar **lDataRegion = (gchar **)g_array_free (pClient->pPrivate->lDelayedProperties, FALSE);

            if (lDataRegion != NULL)
            {
                g_strfreev (lDataRegion);
            }

            pClient->pPrivate->lDelayedProperties = g_array_new (TRUE, FALSE, sizeof (gchar *));
        }
    }

    PropertiesListener pListener = {0};
    pListener.nId = nId;
    pListener.pCallback = pCallback;
    pListener.pUserData = pUserData;
    pListener.bReplied = FALSE;

    g_array_append_val (pClient->pPrivate->lDelayedPropertyListeners, pListener);

    if (pClient->pPrivate->nDelayedIdle == 0)
    {
        pClient->pPrivate->nDelayedIdle = g_idle_add (menuClientGetPropertiesIdle, pClient);
    }

    if (pClient->pPrivate->lDelayedPropertyListeners->len == 100)
    {
        menuClientFlushPendingProperties (pClient);
    }
}

static void menuClientOnMenuItemPropertiesReceived (GVariant *dProperties, GError *pError, gpointer pData)
{
    g_return_if_fail (IS_MENU_ITEM (pData));
    MenuItem *pItem = MENU_ITEM (pData);

    if (pError != NULL)
    {
        g_warning ("Error getting properties on a menuitem: %s", pError->message);

        goto out;
    }

    if (dProperties == NULL)
    {
        goto out;
    }

    gboolean bType = g_variant_is_of_type (dProperties, G_VARIANT_TYPE ("a{sv}"));

    if (!bType)
    {
        const gchar *sString = g_variant_get_type_string (dProperties);
        g_warning ("Properties are of type '%s' instead of type '%s'", sString, "a{sv}");

        goto out;
    }

    GVariantIter cIterator;
    g_variant_iter_init (&cIterator, dProperties);
    gchar *sKey = NULL;
    GVariant *pValue = NULL;

    while (g_variant_iter_loop (&cIterator, "{sv}", &sKey, &pValue))
    {
        menuItemSetPropertyVariant (pItem, sKey, pValue);
    }

    out:

    g_object_unref (pData);
}

static void menuClientOnMenuItemPropertiesReplaced (GVariant *dProperties, GError *pError, gpointer pData)
{
    g_return_if_fail (IS_MENU_ITEM (pData));
    gboolean bHaveError = FALSE;

    if (pError != NULL)
    {
        gint nId = menuItemGetId (MENU_ITEM (pData));
        g_warning ("Unable to replace properties on %d: %s", nId, pError->message);
        bHaveError = TRUE;
    }

    if (dProperties == NULL)
    {
        bHaveError = TRUE;
    }

    MenuItemPrivate *pMenuItemPrivate = MENU_ITEM (pData)->pPrivate;
    GList *lCurrentProperties = g_hash_table_get_keys (pMenuItemPrivate->dProperties);
    GList *lTemporary = NULL;
    gboolean bType = FALSE;

    if (!bHaveError)
    {
        bType = g_variant_is_of_type (dProperties, G_VARIANT_TYPE ("a{sv}"));
    }

    if (!bHaveError && bType)
    {
        GVariantIter cIterator;
        g_variant_iter_init (&cIterator, dProperties);
        gchar *sName = NULL;
        GVariant *pValue = NULL;

        while (g_variant_iter_loop (&cIterator, "{sv}", &sName, &pValue))
        {
            for (lTemporary = lCurrentProperties; lTemporary != NULL; lTemporary = g_list_next (lTemporary))
            {
                gint nComparison = g_strcmp0 ((gchar*) lTemporary->data, sName);

                if (nComparison == 0)
                {
                    lCurrentProperties = g_list_delete_link (lCurrentProperties, lTemporary);

                    break;
                }
            }
        }
    }

    for (lTemporary = lCurrentProperties; lTemporary != NULL && bHaveError == FALSE; lTemporary = g_list_next (lTemporary))
    {
        menuItemRemoveProperty (MENU_ITEM (pData), (const gchar *)lTemporary->data);
    }

    g_list_free (lCurrentProperties);

    if (!bHaveError)
    {
        menuClientOnMenuItemPropertiesReceived (dProperties, pError, pData);
    }
    else
    {
        g_object_unref (pData);
    }
}

static void menuClientOnNewMenuItemPropertiesReceived (GVariant *dProperties, GError *pError, gpointer pData)
{
    g_return_if_fail (pData != NULL);
    NewItemPropertyData *pPropertyData = (NewItemPropertyData *)pData;

    if (pError != NULL)
    {
        g_debug ("Error getting properties on a new menuitem: %s", pError->message);

        goto out;
    }

    if (dProperties == NULL)
    {
        g_warning ("Not realizing new item as properties for it were unavailable");

        goto out;
    }

    g_object_ref (pPropertyData->pItem);
    menuClientOnMenuItemPropertiesReceived (dProperties, pError, pPropertyData->pItem);
    gboolean bHandled = FALSE;
    const gchar *sType = menuItemGetProperty (pPropertyData->pItem, "type");
    TypeHandler *pTypeHandler = NULL;

    if (sType != NULL)
    {
        pTypeHandler = (TypeHandler*) g_hash_table_lookup (pPropertyData->pClient->pPrivate->dTypeHandlers, sType);
    }
    else
    {
        pTypeHandler = (TypeHandler*) g_hash_table_lookup (pPropertyData->pClient->pPrivate->dTypeHandlers, "standard");
    }

    if (pTypeHandler != NULL && pTypeHandler->pCallback != NULL)
    {
        bHandled = pTypeHandler->pCallback (pPropertyData->pItem, pPropertyData->pParent, pPropertyData->pClient, pTypeHandler->pUserData);
    }

    if (pPropertyData->pItem->pPrivate->bRealized)
    {
        gint nItemId = menuItemGetId (pPropertyData->pItem);
        g_warning ("Realized entry realized again?  ID: %d", nItemId);
    }

    pPropertyData->pItem->pPrivate->bRealized = TRUE;
    g_signal_emit (G_OBJECT (pPropertyData->pItem), m_lMenuItemSignals[MENU_ITEM_SIGNAL_REALIZED], 0, TRUE);

    if (!bHandled)
    {
        g_signal_emit (G_OBJECT (pPropertyData->pClient), m_lMenuClientSignals[MENU_CLIENT_SIGNAL_NEW_MENU_ITEM], 0, pPropertyData->pItem, TRUE);
    }

    out:

    g_object_unref (pPropertyData->pItem);
    g_free (pPropertyData);
}

static MenuItem* menuClientCreateMenuItemFromLayout (gint nId, MenuClient *pClient, MenuItem *pParent)
{
    ClientMenuItem *pClientMenuItem = CLIENT_MENU_ITEM (g_object_new (CLIENT_MENU_ITEM_TYPE, "id", nId, NULL));
    pClientMenuItem->pPrivate->pClient = pClient;
    MenuItem *pItem = MENU_ITEM (pClientMenuItem);

    if (pParent == NULL)
    {
        menuItemSetRoot (pItem, TRUE);
    }

    NewItemPropertyData *pPropertyData = g_new0 (NewItemPropertyData, 1);

    if (pPropertyData != NULL)
    {
        pPropertyData->pClient = pClient;
        pPropertyData->pItem = pItem;
        pPropertyData->pParent = pParent;
        g_object_ref (pItem);
        menuClientGetMenuItemProperties (pClient, nId, NULL, menuClientOnNewMenuItemPropertiesReceived, pPropertyData);
    }
    else
    {
        g_warning ("Unable to allocate memory to get properties for menuitem.  This menuitem will never be realized.");
    }

    return pItem;
}

static MenuItem* menuClientParseMenuLayout (MenuClient *pClient, GVariant *pLayout, MenuItem *pItem, MenuItem *pParent, GDBusProxy *pProxy)
{
    if (pLayout == NULL)
    {
        return NULL;
    }

    GVariant *pIdValue = g_variant_get_child_value (pLayout, 0);
    gint nId = g_variant_get_int32 (pIdValue);
    g_variant_unref (pIdValue);

    if (nId < 0)
    {
        return NULL;
    }

    g_return_val_if_fail (pItem != NULL, NULL);
    g_return_val_if_fail (nId == menuItemGetId (pItem), NULL);
    GVariant *lChildrenVariant = g_variant_get_child_value (pLayout, 2);
    GVariantIter cChildrenIterator;
    g_variant_iter_init (&cChildrenIterator, lChildrenVariant);
    GList *lOldChildren = g_list_copy (menuItemGetChildren (pItem));
    GVariant *pChild = NULL;
    guint nPosition = 0;

    while ((pChild = g_variant_iter_next_value (&cChildrenIterator)) != NULL)
    {
        gboolean bType = g_variant_is_of_type (pChild, G_VARIANT_TYPE_VARIANT);

        if (bType)
        {
            GVariant *pTemporary = g_variant_get_variant (pChild);
            g_variant_unref (pChild);
            pChild = pTemporary;
        }

        GVariant *pChildIdVariant = g_variant_get_child_value (pChild, 0);
        gint nChildId = g_variant_get_int32 (pChildIdVariant);
        g_variant_unref (pChildIdVariant);

        if (nChildId < 0)
        {
            g_variant_unref (pChild);

            continue;
        }

        MenuItem *pChildMenuItem = NULL;

        for (GList *lChildSearch = lOldChildren; lChildSearch != NULL; lChildSearch = g_list_next (lChildSearch))
        {
            MenuItem *pExistingChildMenuItem = MENU_ITEM (lChildSearch->data);
            gint nId = menuItemGetId (pExistingChildMenuItem);

            if (nChildId == nId)
            {
                GVariant *pChildProperties = g_variant_get_child_value (pChild, 1);
                GVariantIter cIterator;
                g_variant_iter_init (&cIterator, pChildProperties);
                gchar *sProperty = NULL;
                GVariant *pValue = NULL;
                GVariant *pNewType = NULL;
                GVariant *pOldType = NULL;

                while (g_variant_iter_loop (&cIterator, "{sv}", &sProperty, &pValue))
                {
                    gint nPropertyComp = g_strcmp0 (sProperty, "type");

                    if (nPropertyComp == 0)
                    {
                        pNewType = pValue;

                        break;
                    }
                }

                g_variant_unref (pChildProperties);
                pOldType = menuItemGetPropertyVariant (pExistingChildMenuItem, "type");
                gboolean bSameType = FALSE;

                if (pOldType != NULL && pNewType != NULL)
                {
                    gint nComparison = g_variant_compare (pOldType, pNewType);
                    bSameType = (nComparison == 0);
                }

                if ((pOldType == NULL && pNewType == NULL) || bSameType)
                {
                    lOldChildren = g_list_remove (lOldChildren, pExistingChildMenuItem);
                    pChildMenuItem = pExistingChildMenuItem;
                }

                break;
            }
        }

        if (pChildMenuItem == NULL)
        {
            pChildMenuItem = menuClientCreateMenuItemFromLayout (nChildId, pClient, pItem);
            pChildMenuItem->pPrivate->pParent = G_OBJECT (pItem);
            g_object_add_weak_pointer (G_OBJECT (pItem), (gpointer *) &pChildMenuItem->pPrivate->pParent);

            if (pItem->pPrivate->lChildren == NULL)
            {
                gboolean bHasChildDisplay = menuItemHasProperty (pItem, "children-display");

                if (!bHasChildDisplay)
                {
                    GVariant *pChildDisplay = g_variant_new_string ("submenu");
                    menuItemSetPropertyVariant (pItem, "children-display", pChildDisplay);
                }
            }

            pItem->pPrivate->lChildren = g_list_insert (pItem->pPrivate->lChildren, pChildMenuItem, nPosition);
            g_object_ref (G_OBJECT (pChildMenuItem));
            g_signal_emit (G_OBJECT (pItem), m_lMenuItemSignals[MENU_ITEM_SIGNAL_CHILD_ADDED], 0, pChildMenuItem, nPosition, TRUE);
            g_object_unref (pChildMenuItem);
        }
        else
        {
            gint nOldPosition = g_list_index (pItem->pPrivate->lChildren, pChildMenuItem);

            if (nOldPosition == -1)
            {
                g_warning ("Can not reorder child that isn't actually a child.");
            }
            else if (nOldPosition != (gint) nPosition)
            {
                pItem->pPrivate->lChildren = g_list_remove (pItem->pPrivate->lChildren, pChildMenuItem);
                pItem->pPrivate->lChildren = g_list_insert (pItem->pPrivate->lChildren, pChildMenuItem, nPosition);
                g_signal_emit (G_OBJECT (pItem), m_lMenuItemSignals[MENU_ITEM_SIGNAL_CHILD_MOVED], 0, pChildMenuItem, nPosition, nOldPosition, TRUE);
            }

            g_object_ref (pChildMenuItem);
            gint nChildId = menuItemGetId (pChildMenuItem);
            menuClientGetMenuItemProperties (pClient, nChildId, NULL, menuClientOnMenuItemPropertiesReplaced, pChildMenuItem);
        }

        if (pChildMenuItem != NULL)
        {
            GVariant *pChildProperties = g_variant_get_child_value (pChild, 1);
            GVariantIter cIterator;
            g_variant_iter_init (&cIterator, pChildProperties);
            gchar *sProperty = NULL;
            GVariant *pValue = NULL;

            while (g_variant_iter_loop (&cIterator, "{sv}", &sProperty, &pValue))
            {
                gint nTypeCompared = g_strcmp0 (sProperty, "type");

                if (nTypeCompared == 0)
                {
                    menuItemSetPropertyVariant (pChildMenuItem, sProperty, pValue);
                }
            }

            g_variant_iter_init (&cIterator, pChildProperties);

            while (g_variant_iter_loop (&cIterator, "{sv}", &sProperty, &pValue))
            {
                menuItemSetPropertyVariant (pChildMenuItem, sProperty, pValue);
            }

            g_variant_unref (pChildProperties);
        }

        nPosition++;
        g_variant_unref (pChild);
    }

    GList *lOldChildList = NULL;

    for (lOldChildList = lOldChildren; lOldChildList != NULL; lOldChildList = g_list_next (lOldChildList))
    {
        MenuItem *pOldItem = MENU_ITEM (lOldChildList->data);
        MenuItemPrivate *pOldPrivate = pOldItem->pPrivate;

        if (pOldPrivate->pParent != G_OBJECT (pItem))
        {
            g_warning ("Trying to remove a child that doesn't believe we're its parent.");

            continue;
        }

        pItem->pPrivate->lChildren = g_list_remove (pItem->pPrivate->lChildren, pOldItem);
        g_object_remove_weak_pointer (pOldPrivate->pParent, (gpointer *) &pOldPrivate->pParent);
        pOldPrivate->pParent = NULL;
        g_signal_emit (G_OBJECT (pItem), m_lMenuItemSignals[MENU_ITEM_SIGNAL_CHILD_REMOVED], 0, pOldItem, TRUE);
        g_object_unref (G_OBJECT (pOldItem));

        if (pItem->pPrivate->lChildren == NULL)
        {
            menuItemRemoveProperty (pItem, "children-display");
        }
    }

    g_list_free (lOldChildren);

    if (pParent != NULL && menuItemGetId (pParent) == 0)
    {
        menuClientFlushPendingProperties (pClient);
    }

    g_variant_iter_init (&cChildrenIterator, lChildrenVariant);
    pChild = g_variant_iter_next_value (&cChildrenIterator);
    GList *lChildren = menuItemGetChildren (pItem);

    while (pChild != NULL && lChildren != NULL)
    {
        gboolean bSameType = g_variant_is_of_type (pChild, G_VARIANT_TYPE_VARIANT);

        if (bSameType)
        {
            GVariant *pTemporary = g_variant_get_variant (pChild);
            g_variant_unref (pChild);
            pChild = pTemporary;
        }

        GVariant *pMenuItemIdVariant = g_variant_get_child_value (pChild, 0);
        gint nMenuItemId = g_variant_get_int32 (pMenuItemIdVariant);
        g_variant_unref (pMenuItemIdVariant);

        if (nMenuItemId < 0)
        {
            g_variant_unref (pChild);
            pChild = g_variant_iter_next_value (&cChildrenIterator);

            continue;
        }

        menuClientParseMenuLayout (pClient, pChild, MENU_ITEM (lChildren->data), pItem, pProxy);
        g_variant_unref (pChild);
        pChild = g_variant_iter_next_value (&cChildrenIterator);
        lChildren = g_list_next (lChildren);
    }

    g_variant_unref (lChildrenVariant);

    if (pChild != NULL)
    {
        g_warning ("Sync failed, now we've got extra layout nodes.");
    }

    if (lChildren != NULL)
    {
        g_warning ("Sync failed, now we've got extra menu items.");
    }

    return pItem;
}

static void menuClientOnLayoutUpdateFinished (GObject *pProxy, GAsyncResult *pResult, gpointer pUserData);
static void menuClientUpdateMenuLayout (MenuClient *pClient);

static void menuClientOnLayoutUpdateFinished (GObject *pProxy, GAsyncResult *pResult, gpointer pUserData)
{
    MenuClient *pClient = MENU_CLIENT (pUserData);
    GError *pError = NULL;
    GVariant *pLayout = NULL;
    GVariant *pParameters = g_dbus_proxy_call_finish (G_DBUS_PROXY (pProxy), pResult, &pError);

    if (pError != NULL)
    {
        g_warning ("Getting layout failed: %s", pError->message);
        g_error_free (pError);

        goto out;
    }

    GVariant *pRevisionValue = g_variant_get_child_value (pParameters, 0);
    guint nRevision = g_variant_get_uint32 (pRevisionValue);
    g_variant_unref (pRevisionValue);
    pLayout = g_variant_get_child_value (pParameters, 1);
    MenuItem *pOldRoot = pClient->pPrivate->pRoot;

    if (pClient->pPrivate->pRoot == NULL)
    {
        MenuItem *pNewRoot = menuClientCreateMenuItemFromLayout (0, pClient, NULL);
        pClient->pPrivate->pRoot = pNewRoot;
    }
    else
    {
        MenuItem *pExistingRoot = pClient->pPrivate->pRoot;
        g_object_ref (pExistingRoot);
        gint nRootId = menuItemGetId (pExistingRoot);
        menuClientGetMenuItemProperties (pClient, nRootId, NULL, menuClientOnMenuItemPropertiesReplaced, pExistingRoot);
    }

    MenuItem *pNewRoot = menuClientParseMenuLayout (pClient, pLayout, pClient->pPrivate->pRoot, NULL, pClient->pPrivate->pMenuProxy);
    pClient->pPrivate->pRoot = pNewRoot;

    if (pClient->pPrivate->pRoot == NULL)
    {
        gchar *sLayout = g_variant_print (pLayout, TRUE);
        g_warning ("Unable to parse layout on client %s object %s: %s", pClient->pPrivate->sDbusName, pClient->pPrivate->sDbusObject, sLayout);
        g_free (sLayout);
    }

    if (pClient->pPrivate->pRoot != pOldRoot)
    {
        if (pOldRoot != NULL)
        {
            menuItemSetRoot (pOldRoot, FALSE);
            g_clear_object (&pOldRoot);
        }

        g_signal_emit (G_OBJECT (pClient), m_lMenuClientSignals[MENU_CLIENT_SIGNAL_ROOT_CHANGED], 0, pClient->pPrivate->pRoot, TRUE);
    }

    pClient->pPrivate->nMyRevision = nRevision;
    g_signal_emit (G_OBJECT (pClient), m_lMenuClientSignals[MENU_CLIENT_SIGNAL_LAYOUT_UPDATED], 0, TRUE);

    if (pClient->pPrivate->nMyRevision < pClient->pPrivate->nCurrentRevision)
    {
        menuClientUpdateMenuLayout (pClient);
    }

    out:

    g_clear_object (&pClient->pPrivate->pLayoutCall);

    if (pLayout != NULL)
    {
        g_variant_unref (pLayout);
    }

    if (pParameters != NULL)
    {
        g_variant_unref (pParameters);
    }

    g_object_unref (G_OBJECT (pClient));
}

static void menuClientUpdateMenuLayout (MenuClient *pClient)
{
    MenuClientPrivate *pPrivate = pClient->pPrivate;
    g_return_if_fail (pPrivate->pLayoutProperties != NULL);

    if (pPrivate->pMenuProxy == NULL)
    {
        return;
    }

    gchar *sNameOwner = g_dbus_proxy_get_name_owner (pPrivate->pMenuProxy);

    if (sNameOwner == NULL)
    {
        return;
    }

    g_free (sNameOwner);

    if (pPrivate->pLayoutCall != NULL)
    {
        return;
    }

    pPrivate->pLayoutCall = g_cancellable_new ();
    GVariantBuilder cTuple;
    g_variant_builder_init (&cTuple, G_VARIANT_TYPE_TUPLE);
    GVariant *pVariant = g_variant_new_int32 (0);
    g_variant_builder_add_value (&cTuple, pVariant);
    pVariant = g_variant_new_int32 (-1);
    g_variant_builder_add_value (&cTuple, pVariant);
    g_variant_builder_add_value (&cTuple, pPrivate->pLayoutProperties);
    GVariant *pArguments = g_variant_builder_end (&cTuple);
    g_object_ref (G_OBJECT (pClient));
    g_dbus_proxy_call (pPrivate->pMenuProxy, "GetLayout", pArguments, G_DBUS_CALL_FLAGS_NONE, -1, pPrivate->pLayoutCall, menuClientOnLayoutUpdateFinished, pClient);
}

static void menuClientFinishAboutToShow (ClientAboutToShow *pData, gboolean bNeedUpdate)
{
    g_return_if_fail (pData != NULL);

    if (bNeedUpdate)
    {
        menuClientUpdateMenuLayout (pData->pClient);
    }

    if (pData->pCallback != NULL)
    {
        pData->pCallback (pData->pCallbackData);
    }

    g_object_unref (pData->pClient);
    g_free (pData);
}

static void menuClientFinishAboutToShowPointer (gpointer pData, gpointer pUserData)
{
    menuClientFinishAboutToShow ((ClientAboutToShow *)pData, GPOINTER_TO_INT (pUserData));
}

static void menuClientOnAboutToShowGroupFinished (GObject *pProxy, GAsyncResult *pResult, gpointer pUserData)
{
    GError *pError = NULL;
    GQueue *lAboutToShowQueue = (GQueue *)pUserData;
    GVariant *pParameters = g_dbus_proxy_call_finish (G_DBUS_PROXY (pProxy), pResult, &pError);

    if (pError != NULL)
    {
        g_warning ("Unable to send about_to_show_group: %s", pError->message);
        g_error_free (pError);
        pError = NULL;
    }
    else
    {
        GVariant *lUpdates = g_variant_get_child_value (pParameters, 0);
        GVariantIter cIterator;
        gsize nItems = g_variant_iter_init (&cIterator, lUpdates);

        if (nItems > 0)
        {
            ClientAboutToShow *pFirst = (ClientAboutToShow*) g_queue_peek_head (lAboutToShowQueue);
            menuClientUpdateMenuLayout (pFirst->pClient);
        }

        g_variant_unref (lUpdates);
        g_variant_unref (pParameters);
        pParameters = NULL;
    }

    g_queue_foreach (lAboutToShowQueue, menuClientFinishAboutToShowPointer, GINT_TO_POINTER (FALSE));
    g_queue_free (lAboutToShowQueue);
}

static void menuClientRunAboutToShowCallbacks (gpointer pData, gpointer pUserData)
{
    ClientAboutToShow *pAboutToShowData = (ClientAboutToShow*) pData;

    if (pAboutToShowData->pCallback != NULL)
    {
        gboolean *pGotCallbacks = (gboolean*) pUserData;
        *pGotCallbacks = TRUE;
    }
}

static void menuClientSendAboutToShowIds (gpointer pData, gpointer pUserData)
{
    ClientAboutToShow *pAboutToShowData = (ClientAboutToShow *)pData;
    GVariantBuilder *pBuilder = (GVariantBuilder*) pUserData;
    GVariant *pVariant = g_variant_new_int32 (pAboutToShowData->nId);
    g_variant_builder_add_value (pBuilder, pVariant);
}

static gboolean menuClientProcessAboutToShowIdle (gpointer pUserData)
{
    MenuClient *pClient = MENU_CLIENT (pUserData);
    pClient->pPrivate->nProcessAboutToShowIdle = 0;
    GQueue *lAboutToShowQueue = pClient->pPrivate->lAboutToShowQueue;
    pClient->pPrivate->lAboutToShowQueue = NULL;
    g_return_val_if_fail (lAboutToShowQueue != NULL, FALSE);
    gboolean bGotCallbacks = FALSE;
    g_queue_foreach (lAboutToShowQueue, menuClientRunAboutToShowCallbacks, &bGotCallbacks);
    GVariantBuilder cIdArray;
    g_variant_builder_init (&cIdArray, G_VARIANT_TYPE ("ai"));
    g_queue_foreach (lAboutToShowQueue, menuClientSendAboutToShowIds, &cIdArray);
    GVariant *lIds = g_variant_builder_end (&cIdArray);
    GAsyncReadyCallback pCallback = NULL;
    gpointer pCallbackData = NULL;

    if (bGotCallbacks)
    {
        pCallback = menuClientOnAboutToShowGroupFinished;
        pCallbackData = lAboutToShowQueue;
    }
    else
    {
        g_queue_foreach (lAboutToShowQueue, menuClientFinishAboutToShowPointer, GINT_TO_POINTER (FALSE));
        g_queue_free (lAboutToShowQueue);
    }

    GVariant *pTuple = g_variant_new_tuple (&lIds, 1);
    g_dbus_proxy_call (pClient->pPrivate->pMenuProxy, "AboutToShowGroup", pTuple, G_DBUS_CALL_FLAGS_NONE, -1, NULL, pCallback, pCallbackData);

    return FALSE;
}

static void menuClientOnAboutToShowFinished (GObject *pProxy, GAsyncResult *pResult, gpointer pUserData)
{
    gboolean bNeedUpdate = FALSE;
    GError *pError = NULL;
    ClientAboutToShow *pData = (ClientAboutToShow*) pUserData;
    GVariant *pParameters = g_dbus_proxy_call_finish (G_DBUS_PROXY (pProxy), pResult, &pError);

    if (pError != NULL)
    {
        g_warning ("Unable to send about_to_show: %s", pError->message);
        bNeedUpdate = FALSE;
        g_error_free (pError);
        pError = NULL;
    }
    else
    {
        g_variant_get (pParameters, "(b)", &bNeedUpdate);
        g_variant_unref (pParameters);
    }

    if (pData != NULL)
    {
        menuClientFinishAboutToShow (pData, bNeedUpdate);
    }
}

static void menuClientSendAboutToShow (MenuClient *pClient, gint nId, void (*pCallback) (gpointer pUserData), gpointer pCallbackData)
{
    g_return_if_fail (MENU_CLIENT (pClient));
    g_return_if_fail (nId >= 0);
    g_return_if_fail (pClient->pPrivate != NULL);
    ClientAboutToShow *pData = g_new0 (ClientAboutToShow, 1);
    pData->nId = nId;
    pData->pClient = pClient;
    pData->pCallback = pCallback;
    pData->pCallbackData = pCallbackData;
    g_object_ref (pClient);

    if (pClient->pPrivate->bGroulEventsVariant)
    {
        if (pClient->pPrivate->lAboutToShowQueue == NULL)
        {
            pClient->pPrivate->lAboutToShowQueue = g_queue_new ();
        }

        g_queue_push_tail (pClient->pPrivate->lAboutToShowQueue, pData);

        if (pClient->pPrivate->nProcessAboutToShowIdle == 0)
        {
            pClient->pPrivate->nProcessAboutToShowIdle = g_idle_add (menuClientProcessAboutToShowIdle, pClient);
        }
    }
    else
    {
        GAsyncReadyCallback pDbusCallback = NULL;

        if (pCallback == NULL)
        {
            menuClientFinishAboutToShow (pData, FALSE);
            pData = NULL;
        }
        else
        {
            pDbusCallback = menuClientOnAboutToShowFinished;
        }

        GVariant *pVariant = g_variant_new ("(i)", nId);
        g_dbus_proxy_call (pClient->pPrivate->pMenuProxy, "AboutToShow", pVariant, G_DBUS_CALL_FLAGS_NONE, -1, NULL, pDbusCallback, pData);
    }
}

static void clientMenuItemSendAboutToShow (MenuItem *pMenuItem, void (*pCallback) (MenuItem *pMenuItem, gpointer pUserData), gpointer pCallbackData)
{
    ClientMenuItem *pClientMenuItem = CLIENT_MENU_ITEM (pMenuItem);

    if (pCallback == NULL)
    {
        menuClientSendAboutToShow (pClientMenuItem->pPrivate->pClient, menuItemGetId (pMenuItem), NULL, NULL);
    }
    else
    {
        ClientMenuItemAboutToShow *pData = g_new0 (ClientMenuItemAboutToShow, 1);
        pData->pMenuItem = pMenuItem;
        pData->pCallback = pCallback;
        pData->pCallbackData = pCallbackData;
        g_object_ref (pMenuItem);
        menuClientSendAboutToShow (pClientMenuItem->pPrivate->pClient, menuItemGetId (pMenuItem), clientMenuItemAboutToShowCallback, pData);
    }
}

static void menuClientFinishEventData (EventData *pEventData, GError *pError)
{
    g_signal_emit (pEventData->pClient, m_lMenuClientSignals[MENU_CLIENT_SIGNAL_EVENT_RESULT], 0, pEventData->pMenuItem, pEventData->sEvent, pEventData->pVariant, pEventData->nTimestamp, pError, TRUE);
    g_variant_unref (pEventData->pVariant);
    g_free (pEventData->sEvent);
    g_object_unref (pEventData->pMenuItem);
    g_object_unref (pEventData->pClient);
    g_free (pEventData);
}

static void menuClientOnMenuItemCallFinished (GObject *pProxy, GAsyncResult *pResult, gpointer pUserData)
{
    EventData *pEventData = (EventData *)pUserData;
    GError *pError = NULL;
    GVariant *pParameters = g_dbus_proxy_call_finish (G_DBUS_PROXY (pProxy), pResult, &pError);

    if (pError != NULL)
    {
        g_warning ("Unable to call event '%s' on menu item %d: %s", pEventData->sEvent, menuItemGetId (pEventData->pMenuItem), pError->message);
    }

    menuClientFinishEventData (pEventData, pError);

    if (G_UNLIKELY (pError != NULL))
    {
        g_error_free (pError);
    }

    if (G_LIKELY (pParameters != NULL))
    {
        g_variant_unref (pParameters);
    }
}

static gint menuClientFindEventData (gconstpointer pData, gconstpointer pUserData)
{
    EventData *pEventData = (EventData *)pData;
    gint nId = GPOINTER_TO_INT (pUserData);

    if (pEventData->nId == nId)
    {
        return 0;
    }
    else
    {
        return -1;
    }
}

static void menuClientOnEventGroupFinished (GObject *pProxy, GAsyncResult *pResult, gpointer pUserData)
{
    GQueue *lEvents = (GQueue*) pUserData;
    GError *pError = NULL;
    GVariant *pParameters;
    pParameters = g_dbus_proxy_call_finish (G_DBUS_PROXY (pProxy), pResult, &pError);

    if (pError != NULL)
    {
        g_queue_foreach (lEvents, (GFunc) menuClientFinishEventData, pError);
        g_queue_free (lEvents);
        lEvents = NULL;

        return;
    }

    gint nId = 0;
    GVariant *lArray = g_variant_get_child_value (pParameters, 0);
    GVariantIter cIterator;
    g_variant_iter_init (&cIterator, lArray);

    while (g_variant_iter_loop (&cIterator, "i", &nId))
    {
        GList *lItem = g_queue_find_custom (lEvents, GINT_TO_POINTER (nId), menuClientFindEventData);

        if (lItem != NULL)
        {
            GError *pIdError = g_error_new (menuClientErrorDomain (), MENU_CLIENT_ERROR_ID_NOT_FOUND, "Unable to find ID: %d", nId);
            menuClientFinishEventData ((EventData*) lItem->data, pIdError);
            g_queue_delete_link (lEvents, lItem);
            g_error_free (pIdError);
        }
    }

    g_variant_unref (lArray);
    g_variant_unref (pParameters);
    g_queue_foreach (lEvents, (GFunc) menuClientFinishEventData, NULL);
    g_queue_free (lEvents);
}

static void menuClientAppendEventToBuilder (gpointer pData, gpointer pUserData)
{
    EventData *pEventData = (EventData*) pData;
    GVariantBuilder *pBuilder = (GVariantBuilder*) pUserData;
    GVariantBuilder cTuple;
    g_variant_builder_init (&cTuple, G_VARIANT_TYPE_TUPLE);
    GVariant *pVariant = g_variant_new_int32 (pEventData->nId);
    g_variant_builder_add_value (&cTuple, pVariant);
    pVariant = g_variant_new_string (pEventData->sEvent);
    g_variant_builder_add_value (&cTuple, pVariant);
    pVariant = g_variant_new_variant (pEventData->pVariant);
    g_variant_builder_add_value (&cTuple, pVariant);
    pVariant = g_variant_new_uint32 (pEventData->nTimestamp);
    g_variant_builder_add_value (&cTuple, pVariant);
    GVariant *pTuple = g_variant_builder_end (&cTuple);
    g_variant_builder_add_value (pBuilder, pTuple);
}

static gboolean menuClientSendPendingEvents (gpointer pUserData)
{
    g_return_val_if_fail (IS_MENU_CLIENT (pUserData), FALSE);
    MenuClient *pClient = MENU_CLIENT (pUserData);
    GQueue *lEvents = pClient->pPrivate->lEventsToGo;
    pClient->pPrivate->lEventsToGo = NULL;
    pClient->pPrivate->nEventIdle = 0;
    GVariantBuilder cArray;
    g_variant_builder_init (&cArray, G_VARIANT_TYPE ("a(isvu)"));
    g_queue_foreach (lEvents, menuClientAppendEventToBuilder, &cArray);
    GVariant *lEventsVariant = g_variant_builder_end (&cArray);
    gboolean bPending = g_signal_has_handler_pending (pClient, m_lMenuClientSignals[MENU_CLIENT_SIGNAL_EVENT_RESULT], 0, TRUE);
    GVariant *pTuple = g_variant_new_tuple (&lEventsVariant, 1);

    if (bPending)
    {
        g_dbus_proxy_call (pClient->pPrivate->pMenuProxy, "EventGroup", pTuple, G_DBUS_CALL_FLAGS_NONE, 1000, NULL, menuClientOnEventGroupFinished, lEvents);
    }
    else
    {
        g_dbus_proxy_call (pClient->pPrivate->pMenuProxy, "EventGroup", pTuple, G_DBUS_CALL_FLAGS_NONE, 1000, NULL, NULL, NULL);
        g_queue_foreach (lEvents, (GFunc) menuClientFinishEventData, NULL);
        g_queue_free (lEvents);
    }

    return FALSE;
}

static void clientMenuItemHandleEvent (MenuItem *pMenuItem, const gchar *sName, GVariant *pVariant, guint nTimestamp)
{
    if (pMenuItem == NULL)
    {
        g_warning ("Asked to activate a menuitem that we don't know about");

        return;
    }

    ClientMenuItem *pClientMenuItem = CLIENT_MENU_ITEM (pMenuItem);
    gint nItemId = menuItemGetId (pMenuItem);
    g_return_if_fail (IS_MENU_CLIENT (pClientMenuItem->pPrivate->pClient));
    g_return_if_fail (nItemId >= 0);
    g_return_if_fail (sName != NULL);

    if (pVariant == NULL)
    {
        pVariant = g_variant_new_int32 (0);
    }

    gboolean bHasEventResultHandler = g_signal_has_handler_pending (pClientMenuItem->pPrivate->pClient, m_lMenuClientSignals[MENU_CLIENT_SIGNAL_EVENT_RESULT], 0, TRUE);

    if (!pClientMenuItem->pPrivate->pClient->pPrivate->bGroulEventsVariant && !bHasEventResultHandler)
    {
        GVariant *pParameters = g_variant_new ("(isvu)", nItemId, sName, pVariant, nTimestamp);
        g_dbus_proxy_call (pClientMenuItem->pPrivate->pClient->pPrivate->pMenuProxy, "Event", pParameters, G_DBUS_CALL_FLAGS_NONE, 1000, NULL, NULL, NULL);

        return;
    }

    EventData *pEventData = g_new0 (EventData, 1);
    pEventData->nId = nItemId;
    pEventData->pClient = pClientMenuItem->pPrivate->pClient;
    g_object_ref (pClientMenuItem->pPrivate->pClient);
    pEventData->pMenuItem = pMenuItem;
    g_object_ref (pMenuItem);
    pEventData->sEvent = g_strdup (sName);
    pEventData->nTimestamp = nTimestamp;
    pEventData->pVariant = pVariant;
    g_variant_ref_sink (pVariant);

    if (!pClientMenuItem->pPrivate->pClient->pPrivate->bGroulEventsVariant)
    {
        GVariant *pParameters = g_variant_new ("(isvu)", nItemId, sName, pVariant, nTimestamp);
        g_dbus_proxy_call (pClientMenuItem->pPrivate->pClient->pPrivate->pMenuProxy, "Event", pParameters, G_DBUS_CALL_FLAGS_NONE, 1000, NULL, menuClientOnMenuItemCallFinished, pEventData);
    }
    else
    {
        if (pClientMenuItem->pPrivate->pClient->pPrivate->lEventsToGo == NULL)
        {
            pClientMenuItem->pPrivate->pClient->pPrivate->lEventsToGo = g_queue_new ();
        }

        g_queue_push_tail (pClientMenuItem->pPrivate->pClient->pPrivate->lEventsToGo, pEventData);

        if (pClientMenuItem->pPrivate->pClient->pPrivate->nEventIdle == 0)
        {
            pClientMenuItem->pPrivate->pClient->pPrivate->nEventIdle = g_idle_add (menuClientSendPendingEvents, pClientMenuItem->pPrivate->pClient);
        }
    }
}

static void client_menu_item_class_init (ClientMenuItemClass *pClass)
{
    GObjectClass *pObjectClass = G_OBJECT_CLASS (pClass);
    pObjectClass->dispose = clientMenuItemDispose;
    pObjectClass->finalize = clientMenuItemFinalize;
    MenuItemClass *pMenuItemClass = MENU_ITEM_CLASS (pClass);
    pMenuItemClass->pHandleEvent = clientMenuItemHandleEvent;
    pMenuItemClass->pSendAboutToShow = clientMenuItemSendAboutToShow;
}

static void client_menu_item_init (ClientMenuItem *self)
{
    self->pPrivate = client_menu_item_get_instance_private (self);
}

static void menuClientDispose (GObject *pObject)
{
    MenuClientPrivate *pPrivate = MENU_CLIENT (pObject)->pPrivate;

    if (pPrivate->nDelayedIdle != 0)
    {
        g_source_remove (pPrivate->nDelayedIdle);
        pPrivate->nDelayedIdle = 0;
    }

    if (pPrivate->nEventIdle != 0)
    {
        g_source_remove (pPrivate->nEventIdle);
        pPrivate->nEventIdle = 0;
    }

    if (pPrivate->nProcessAboutToShowIdle != 0)
    {
        g_source_remove (pPrivate->nProcessAboutToShowIdle);
        pPrivate->nProcessAboutToShowIdle = 0;
    }

    if (pPrivate->lEventsToGo != NULL)
    {
        g_warning ("Getting to client dispose with events pending.  This is odd.  Probably there's a ref count problem somewhere, but we're going to be cool about it now and clean up.  But there's probably a bug.");
        GError *pError = g_error_new_literal (menuClientErrorDomain (), MENU_CLIENT_ERROR_DISPOSAL, "Client disposed before event signal returned");
        g_queue_foreach (pPrivate->lEventsToGo, (GFunc) menuClientFinishEventData, pError);
        g_queue_free (pPrivate->lEventsToGo);
        pPrivate->lEventsToGo = NULL;
        g_error_free (pError);
    }

    if (pPrivate->lAboutToShowQueue != NULL)
    {
        g_warning ("Getting to client dispose with about_to_show's pending.  This is odd.  Probably there's a ref count problem somewhere, but we're going to be cool about it now and clean up.  But there's probably a bug.");
        g_queue_foreach (pPrivate->lAboutToShowQueue, menuClientFinishAboutToShowPointer, GINT_TO_POINTER (FALSE));
        g_queue_free (pPrivate->lAboutToShowQueue);
        pPrivate->lAboutToShowQueue = NULL;
    }

    if (pPrivate->lDelayedProperties != NULL)
    {
        gchar **lDataRegion = (gchar**) g_array_free (pPrivate->lDelayedProperties, FALSE);

        if (lDataRegion != NULL)
        {
            g_strfreev (lDataRegion);
        }

        pPrivate->lDelayedProperties = NULL;
    }

    if (pPrivate->lDelayedPropertyListeners != NULL)
    {
        GError *pLocalError = NULL;

        for (guint nIndex = 0; nIndex < pPrivate->lDelayedPropertyListeners->len; nIndex++)
        {
            PropertiesListener *pListener = &g_array_index (pPrivate->lDelayedPropertyListeners, PropertiesListener, nIndex);

            if (!pListener->bReplied)
            {
                if (pLocalError == NULL)
                {
                    g_set_error_literal (&pLocalError, menuClientErrorDomain (), 0, "DbusmenuClient Shutdown");
                }

                pListener->pCallback (NULL, pLocalError, pListener->pUserData);
            }
        }

        if (pLocalError != NULL)
        {
            g_error_free (pLocalError);
        }

        g_array_free (pPrivate->lDelayedPropertyListeners, TRUE);
        pPrivate->lDelayedPropertyListeners = NULL;
    }

    if (pPrivate->pLayoutCall != NULL)
    {
        g_cancellable_cancel (pPrivate->pLayoutCall);
        g_clear_object (&pPrivate->pLayoutCall);
    }

    if (pPrivate->pLayoutProperties != NULL)
    {
        g_variant_unref (pPrivate->pLayoutProperties);
        pPrivate->pLayoutProperties = NULL;
    }

    if (pPrivate->pMenuProxyCancel != NULL)
    {
        g_cancellable_cancel (pPrivate->pMenuProxyCancel);
        g_clear_object (&pPrivate->pMenuProxyCancel);
    }

    if (pPrivate->pMenuProxy != NULL)
    {
        g_signal_handlers_disconnect_matched (pPrivate->pMenuProxy, G_SIGNAL_MATCH_DATA, 0, 0, NULL, NULL, pObject);
        g_clear_object (&pPrivate->pMenuProxy);
    }

    if (pPrivate->nDbusProxy != 0)
    {
        g_bus_unwatch_name (pPrivate->nDbusProxy);
        pPrivate->nDbusProxy = 0;
    }

    if (pPrivate->pSessionBusCancel != NULL)
    {
        g_cancellable_cancel (pPrivate->pSessionBusCancel);
        g_clear_object (&pPrivate->pSessionBusCancel);
    }

    g_clear_object (&pPrivate->pSessionBus);
    g_clear_object (&pPrivate->pRoot);

    G_OBJECT_CLASS (menu_client_parent_class)->dispose (pObject);
}

static void menuClientFinalize (GObject *pObject)
{
    MenuClientPrivate *pPrivate = MENU_CLIENT (pObject)->pPrivate;
    g_free (pPrivate->sDbusName);
    g_free (pPrivate->sDbusObject);

    if (pPrivate->dTypeHandlers != NULL)
    {
        g_hash_table_destroy (pPrivate->dTypeHandlers);
    }

    if (pPrivate->lIconDirectories != NULL)
    {
        g_strfreev (pPrivate->lIconDirectories);
        pPrivate->lIconDirectories = NULL;
    }

    G_OBJECT_CLASS (menu_client_parent_class)->finalize (pObject);
}

static void menuClientOnSessionBusReady (GObject *pObject, GAsyncResult *pResult, gpointer pUserData);
static void menuClientOnDbusOwnerChanged (GDBusConnection *pConnection, const gchar *sName, const gchar *sNameOwner, gpointer pUserData);
static void menuClientBuildDbusProxy (MenuClient *pClient);
static void menuClientOnProxyDestroyed (GObject *pProxy, gpointer pUserData);
static void menuClientOnMenuProxyNameChanged (GObject *pObject, GParamSpec *pSpec, gpointer pUserData);
static void menuClientOnMenuProxyBuilt (GObject *pObject, GAsyncResult *pResult, gpointer pUserData);
static void menuClientBuildMenuProxies (MenuClient *pClient);

static void menuClientOnSessionBusReady (GObject *pObject G_GNUC_UNUSED, GAsyncResult *pResult, gpointer pUserData)
{
    GError *pError = NULL;
    GDBusConnection *pBus = g_bus_get_finish (pResult, &pError);

    if (pError != NULL)
    {
        g_warning ("Unable to get session bus: %s", pError->message);
        g_error_free (pError);

        return;
    }

    MenuClient *pClient = MENU_CLIENT (pUserData);
    pClient->pPrivate->pSessionBus = pBus;
    g_clear_object (&pClient->pPrivate->pSessionBusCancel);
    menuClientBuildMenuProxies (MENU_CLIENT (pUserData));
}

static void menuClientOnMenuProxyPropertiesChanged (GDBusProxy *pProxy G_GNUC_UNUSED, GVariant *dProperties, GStrv lInvalidatedProperties, gpointer pUserData)
{
    MenuClientPrivate *pPrivate = MENU_CLIENT (pUserData)->pPrivate;
    TextDirection eOldDirection = pPrivate->eTextDirection;
    MenuStatus eOldStatus = pPrivate->eStatus;
    gboolean bDirectoriesChanged = FALSE;
    gint nIndex = 0;

    for (gchar *sInvalidProperty = lInvalidatedProperties[nIndex]; sInvalidProperty != NULL; sInvalidProperty = lInvalidatedProperties[++nIndex])
    {
        gint nCompareDirection = g_strcmp0 (sInvalidProperty, "TextDirection");

        if (nCompareDirection == 0)
        {
            pPrivate->eTextDirection = TEXT_DIRECTION_NONE;
        }

        gint nCompareStatus = g_strcmp0 (sInvalidProperty, "Status");

        if (nCompareStatus == 0)
        {
            pPrivate->eStatus = MENU_STATUS_NORMAL;
        }

        gint nComparePath = g_strcmp0 (sInvalidProperty, "IconThemePath");

        if (nComparePath == 0)
        {
            if (pPrivate->lIconDirectories != NULL)
            {
                bDirectoriesChanged = TRUE;
                g_strfreev (pPrivate->lIconDirectories);
                pPrivate->lIconDirectories = NULL;
            }
        }
    }

    GVariantIter cIterator;
    gchar *sKey = NULL;
    GVariant *pValue = NULL;
    g_variant_iter_init (&cIterator, dProperties);

    while (g_variant_iter_loop (&cIterator, "{sv}", &sKey, &pValue))
    {
        gint nCompareDirection = g_strcmp0 (sKey, "TextDirection");

        if (nCompareDirection == 0)
        {
            gboolean bVariant = g_variant_is_of_type (pValue, G_VARIANT_TYPE_VARIANT);

            if (bVariant)
            {
                GVariant *pUnwrappedValue = g_variant_get_variant (pValue);
                g_variant_unref (pValue);
                pValue = pUnwrappedValue;
            }

            const gchar *sNick = g_variant_get_string (pValue, NULL);
            pPrivate->eTextDirection = textDirectionGetValueFromNick (sNick);
        }

        gint nCompareStatus = g_strcmp0 (sKey, "Status");

        if (nCompareStatus == 0)
        {
            gboolean bVariant = g_variant_is_of_type (pValue, G_VARIANT_TYPE_VARIANT);

            if (bVariant)
            {
                GVariant *pUnwrappedValue = g_variant_get_variant (pValue);
                g_variant_unref (pValue);
                pValue = pUnwrappedValue;
            }

            pPrivate->eStatus = menuStatusGetValueFromNick (g_variant_get_string (pValue, NULL));
        }

        gint nComparePath = g_strcmp0 (sKey, "IconThemePath");

        if (nComparePath == 0)
        {
            if (pPrivate->lIconDirectories != NULL)
            {
                g_strfreev (pPrivate->lIconDirectories);
                pPrivate->lIconDirectories = NULL;
            }

            pPrivate->lIconDirectories = g_variant_dup_strv (pValue, NULL);
            bDirectoriesChanged = TRUE;
        }

        gint nCompareVersion = g_strcmp0 (sKey, "Version");

        if (nCompareVersion == 0)
        {
            guint32 nRemoteVersion = 0;
            gboolean bUint32 = g_variant_is_of_type (pValue, G_VARIANT_TYPE_UINT32);

            if (bUint32)
            {
                nRemoteVersion = g_variant_get_uint32 (pValue);
            }

            if (nRemoteVersion >= 3)
            {
                pPrivate->bGroulEventsVariant = TRUE;
            }
            else
            {
                pPrivate->bGroulEventsVariant = FALSE;
            }
        }
    }

    if (eOldDirection != pPrivate->eTextDirection)
    {
        g_object_notify (G_OBJECT (pUserData), "text-direction");
    }

    if (eOldStatus != pPrivate->eStatus)
    {
        g_object_notify (G_OBJECT (pUserData), "status");
    }

    if (bDirectoriesChanged)
    {
        g_signal_emit (G_OBJECT (pUserData), m_lMenuClientSignals[MENU_CLIENT_SIGNAL_ICON_THEME_DIRS], 0, pPrivate->lIconDirectories, TRUE);
    }
}

static void menuClientOnDbusOwnerChanged (GDBusConnection *pConnection G_GNUC_UNUSED, const gchar *sName G_GNUC_UNUSED, const gchar *sNameOwner G_GNUC_UNUSED, gpointer pUserData)
{
    g_return_if_fail (IS_MENU_CLIENT (pUserData));
    MenuClient *pClient = MENU_CLIENT (pUserData);
    menuClientBuildMenuProxies (pClient);
}

static void menuClientBuildDbusProxy (MenuClient *pClient)
{
    if (pClient->pPrivate->nDbusProxy != 0)
    {
        return;
    }

    pClient->pPrivate->nDbusProxy = g_bus_watch_name_on_connection (pClient->pPrivate->pSessionBus, pClient->pPrivate->sDbusName, G_BUS_NAME_WATCHER_FLAGS_NONE, menuClientOnDbusOwnerChanged, NULL, pClient, NULL);
}

static void menuClientOnProxyDestroyed (GObject *pProxy, gpointer pUserData)
{
    MenuClientPrivate *pPrivate = MENU_CLIENT (pUserData)->pPrivate;

    if (pPrivate->pRoot != NULL)
    {
        g_clear_object (&pPrivate->pRoot);
        g_signal_emit (G_OBJECT (pUserData), m_lMenuClientSignals[MENU_CLIENT_SIGNAL_ROOT_CHANGED], 0, NULL, TRUE);
        g_signal_emit (G_OBJECT (pUserData), m_lMenuClientSignals[MENU_CLIENT_SIGNAL_LAYOUT_UPDATED], 0, TRUE);
    }

    if ((gpointer) pPrivate->pMenuProxy == (gpointer) pProxy)
    {
        if (pPrivate->pLayoutCall != NULL)
        {
            g_cancellable_cancel (pPrivate->pLayoutCall);
            g_clear_object (&pPrivate->pLayoutCall);
        }
    }

    pPrivate->nCurrentRevision = 0;
    pPrivate->nMyRevision = 0;
    menuClientBuildDbusProxy (MENU_CLIENT (pUserData));
}

static void menuClientOnMenuProxyNameChanged (GObject *pObject, GParamSpec *pSpec G_GNUC_UNUSED, gpointer pUserData)
{
    GDBusProxy *pProxy = G_DBUS_PROXY (pObject);
    gchar *sNameOwner = g_dbus_proxy_get_name_owner (pProxy);

    if (sNameOwner == NULL)
    {
        menuClientOnProxyDestroyed (G_OBJECT (pProxy), pUserData);
    }
    else
    {
        g_free (sNameOwner);
        menuClientUpdateMenuLayout (MENU_CLIENT (pUserData));
    }
}

static void menuClientOnItemActivated (GDBusProxy *pProxy G_GNUC_UNUSED, gint nId, guint nTimestamp, MenuClient *pClient)
{
    g_return_if_fail (IS_MENU_CLIENT (pClient));

    if (pClient->pPrivate->pRoot == NULL)
    {
        g_warning ("Asked to activate item %d when we don't have a menu structure.", nId);

        return;
    }

    MenuItem *pMenuItem = menuItemFindById (pClient->pPrivate->pRoot, nId);

    if (pMenuItem == NULL)
    {
        g_warning ("Unable to find menu item %d to activate.", nId);

        return;
    }

    g_signal_emit (G_OBJECT (pClient), m_lMenuClientSignals[MENU_CLIENT_SIGNAL_ITEM_ACTIVATE], 0, pMenuItem, nTimestamp, TRUE);
}

static void menuClientOnLayoutUpdated (GDBusProxy *pProxy G_GNUC_UNUSED, guint nRevision, gint nParentId G_GNUC_UNUSED, MenuClient *pClient)
{
    pClient->pPrivate->nCurrentRevision = nRevision;

    if (pClient->pPrivate->nCurrentRevision > pClient->pPrivate->nMyRevision)
    {
        menuClientUpdateMenuLayout (pClient);
    }
}

static void menuClientOnItemPropertyUpdated (GDBusProxy *pProxy G_GNUC_UNUSED, gint nId, gchar *sProperty, GVariant *pValue, MenuClient *pClient)
{
    g_return_if_fail (pClient->pPrivate->pRoot != NULL);

    MenuItem *pMenuItem = menuItemFindById (pClient->pPrivate->pRoot, nId);

    if (pMenuItem == NULL)
    {
        return;
    }

    menuItemSetPropertyVariant (pMenuItem, sProperty, pValue);
}

static void menuClientOnItemUpdated (GDBusProxy *pProxy G_GNUC_UNUSED, gint nId, MenuClient *pClient)
{
    g_return_if_fail (pClient->pPrivate->pRoot != NULL);

    MenuItem *pMenuItem = menuItemFindById (pClient->pPrivate->pRoot, nId);
    g_return_if_fail (pMenuItem != NULL);

    g_debug ("Getting properties");
    g_object_ref (pMenuItem);
    menuClientGetMenuItemProperties (pClient, nId, NULL, menuClientOnMenuItemPropertiesReceived, pMenuItem);
}

static void menuClientOnMenuProxySignal (GDBusProxy *pProxy, gchar *sSender G_GNUC_UNUSED, gchar *sSignalName, GVariant *pParameters, gpointer pUserData)
{
    g_return_if_fail (IS_MENU_CLIENT (pUserData));
    MenuClient *pClient = MENU_CLIENT (pUserData);
    gint nCompareLayout = g_strcmp0 (sSignalName, "LayoutUpdated");
    gint nCompareProperties = g_strcmp0 (sSignalName, "ItemsPropertiesUpdated");
    gint nCompareProperty = g_strcmp0 (sSignalName, "ItemPropertyUpdated");
    gint nCompareItem = g_strcmp0 (sSignalName, "ItemUpdated");
    gint nCompareActivation = g_strcmp0 (sSignalName, "ItemActivationRequested");

    if (nCompareLayout == 0)
    {
        guint nRevision = 0;
        gint nParentId = 0;
        g_variant_get (pParameters, "(ui)", &nRevision, &nParentId);
        menuClientOnLayoutUpdated (pProxy, nRevision, nParentId, pClient);
    }
    else if (pClient->pPrivate->pRoot == NULL)
    {
    }
    else if (nCompareProperties == 0)
    {
        GVariantIter cRemovedItemsIterator;
        GVariant *lRemovedItems = g_variant_get_child_value (pParameters, 1);
        g_variant_iter_init (&cRemovedItemsIterator, lRemovedItems);
        GVariant *pRemovedItem = NULL;

        while ((pRemovedItem = g_variant_iter_next_value (&cRemovedItemsIterator)) != NULL)
        {
            GVariant *pIdValue = g_variant_get_child_value (pRemovedItem, 0);
            gint nId = g_variant_get_int32 (pIdValue);
            g_variant_unref (pIdValue);
            MenuItem *pMenuItem = menuItemFindById (pClient->pPrivate->pRoot, nId);

            if (pMenuItem == NULL)
            {
                continue;
            }

            GVariantIter cPropertiesIterator;
            GVariant *pPropertiesVariant = g_variant_get_child_value (pRemovedItem, 1);
            g_variant_iter_init (&cPropertiesIterator, pPropertiesVariant);
            gchar *sProperty = NULL;

            while (g_variant_iter_loop (&cPropertiesIterator, "s", &sProperty))
            {
                menuItemRemoveProperty (pMenuItem, sProperty);
            }

            g_variant_unref (pRemovedItem);
            g_variant_unref (pPropertiesVariant);
        }

        g_variant_unref (lRemovedItems);
        GVariantIter cItemsIterator;
        GVariant *lItems = g_variant_get_child_value (pParameters, 0);
        g_variant_iter_init (&cItemsIterator, lItems);
        GVariant *pItem = NULL;

        while ((pItem = g_variant_iter_next_value (&cItemsIterator)) != NULL)
        {
            GVariant *pIdValue = g_variant_get_child_value (pItem, 0);
            gint nId = g_variant_get_int32 (pIdValue);
            g_variant_unref (pIdValue);
            GVariantIter cPropertiesIterator;
            GVariant *pPropertiesVariant = g_variant_get_child_value (pItem, 1);
            g_variant_iter_init (&cPropertiesIterator, pPropertiesVariant);
            gchar *sProperty = NULL;
            GVariant *pValue = NULL;

            while (g_variant_iter_loop (&cPropertiesIterator, "{sv}", &sProperty, &pValue))
            {
                GVariant *pInternalValue = pValue;
                gboolean bVariant = g_variant_is_of_type (pValue, G_VARIANT_TYPE_VARIANT);

                if (G_LIKELY (bVariant))
                {
                    pInternalValue = g_variant_get_variant (pValue);
                }

                menuClientOnItemPropertyUpdated (pProxy, nId, sProperty, pInternalValue, pClient);

                if (pInternalValue != pValue)
                {
                    g_variant_unref (pInternalValue);
                }
            }

            g_variant_unref (pPropertiesVariant);
            g_variant_unref (pItem);
        }

        g_variant_unref (lItems);
    }
    else if (nCompareProperty == 0)
    {
        gint nId = 0;
        gchar *sProperty = NULL;
        GVariant *pValue = NULL;
        g_variant_get (pParameters, "(isv)", &nId, &sProperty, &pValue);
        menuClientOnItemPropertyUpdated (pProxy, nId, sProperty, pValue, pClient);
        g_free (sProperty);
        g_variant_unref (pValue);
    }
    else if (nCompareItem == 0)
    {
        gint nId = 0;
        g_variant_get (pParameters, "(i)", &nId);
        menuClientOnItemUpdated (pProxy, nId, pClient);
    }
    else if (nCompareActivation == 0)
    {
        gint nId = 0;
        guint nTimestamp = 0;
        g_variant_get (pParameters, "(iu)", &nId, &nTimestamp);
        menuClientOnItemActivated (pProxy, nId, nTimestamp, pClient);
    }
    else
    {
        g_warning ("Received signal '%s' from menu proxy that is unknown", sSignalName);
    }
}

static void menuClientOnMenuProxyBuilt (GObject *pObject G_GNUC_UNUSED, GAsyncResult *pResult, gpointer pUserData)
{
    GError *pError = NULL;
    GDBusProxy *pProxy = g_dbus_proxy_new_finish (pResult, &pError);

    if (pError != NULL)
    {
        g_warning ("Unable to get menu proxy: %s", pError->message);
        g_error_free (pError);

        return;
    }

    MenuClient *pClient = MENU_CLIENT (pUserData);
    g_return_if_fail (pClient != NULL);
    g_return_if_fail (pClient->pPrivate != NULL);
    pClient->pPrivate->pMenuProxy = pProxy;
    g_clear_object (&pClient->pPrivate->pMenuProxyCancel);
    GVariant *pTextDirection = g_dbus_proxy_get_cached_property (pClient->pPrivate->pMenuProxy, "TextDirection");

    if (pTextDirection != NULL)
    {
        gboolean bVariant = g_variant_is_of_type (pTextDirection, G_VARIANT_TYPE_VARIANT);

        if (bVariant)
        {
            GVariant *pUnwrappedValue = g_variant_get_variant (pTextDirection);
            g_variant_unref (pTextDirection);
            pTextDirection = pUnwrappedValue;
        }

        const gchar *sDirection = g_variant_get_string (pTextDirection, NULL);
        pClient->pPrivate->eTextDirection = textDirectionGetValueFromNick (sDirection);
        g_object_notify (G_OBJECT (pUserData), "text-direction");
        g_variant_unref (pTextDirection);
        pTextDirection = NULL;
    }

    GVariant *pStatusVariant = g_dbus_proxy_get_cached_property (pClient->pPrivate->pMenuProxy, "Status");

    if (pStatusVariant != NULL)
    {
        gboolean bVariant = g_variant_is_of_type (pStatusVariant, G_VARIANT_TYPE_VARIANT);

        if (bVariant)
        {
            GVariant *pUnwrappedValue = g_variant_get_variant (pStatusVariant);
            g_variant_unref (pStatusVariant);
            pStatusVariant = pUnwrappedValue;
        }

        const gchar *sStatus = g_variant_get_string (pStatusVariant, NULL);
        pClient->pPrivate->eStatus = menuStatusGetValueFromNick (sStatus);
        g_object_notify (G_OBJECT (pUserData), "status");
        g_variant_unref (pStatusVariant);
        pStatusVariant = NULL;
    }

    GVariant *pIconThemePath = g_dbus_proxy_get_cached_property (pClient->pPrivate->pMenuProxy, "IconThemePath");

    if (pIconThemePath != NULL)
    {
        if (pClient->pPrivate->lIconDirectories != NULL)
        {
            g_strfreev (pClient->pPrivate->lIconDirectories);
            pClient->pPrivate->lIconDirectories = NULL;
        }

        pClient->pPrivate->lIconDirectories = g_variant_dup_strv (pIconThemePath, NULL);
        g_signal_emit (G_OBJECT (pClient), m_lMenuClientSignals[MENU_CLIENT_SIGNAL_ICON_THEME_DIRS], 0, pClient->pPrivate->lIconDirectories, TRUE);
        g_variant_unref (pIconThemePath);
        pIconThemePath = NULL;
    }

    GVariant *pVersion = g_dbus_proxy_get_cached_property (pClient->pPrivate->pMenuProxy, "Version");

    if (pVersion != NULL)
    {
        guint32 nRemoteVersion = 0;
        gboolean bUint32 = g_variant_is_of_type (pVersion, G_VARIANT_TYPE_UINT32);

        if (bUint32)
        {
            nRemoteVersion = g_variant_get_uint32 (pVersion);
        }

        gboolean bOldGroulEventsVariant = pClient->pPrivate->bGroulEventsVariant;

        if (nRemoteVersion >= 3)
        {
            pClient->pPrivate->bGroulEventsVariant = TRUE;
        }
        else
        {
            pClient->pPrivate->bGroulEventsVariant = FALSE;
        }

        if (bOldGroulEventsVariant != pClient->pPrivate->bGroulEventsVariant)
        {
            g_object_notify (G_OBJECT (pClient), "group-events");
        }

        g_variant_unref (pVersion);
        pVersion = NULL;
    }

    if (pClient->pPrivate->nDbusProxy != 0)
    {
        g_bus_unwatch_name (pClient->pPrivate->nDbusProxy);
        pClient->pPrivate->nDbusProxy = 0;
    }

    g_signal_connect (pClient->pPrivate->pMenuProxy, "g-signal", G_CALLBACK (menuClientOnMenuProxySignal), pClient);
    g_signal_connect (pClient->pPrivate->pMenuProxy, "notify::g-name-owner", G_CALLBACK (menuClientOnMenuProxyNameChanged), pClient);
    g_signal_connect (pClient->pPrivate->pMenuProxy, "g-properties-changed", G_CALLBACK (menuClientOnMenuProxyPropertiesChanged), pClient);
    gchar *sNameOwner = g_dbus_proxy_get_name_owner (pClient->pPrivate->pMenuProxy);

    if (sNameOwner != NULL)
    {
        menuClientUpdateMenuLayout (pClient);
        g_free (sNameOwner);
    }
}

static void menuClientBuildMenuProxies (MenuClient *pClient)
{
    g_return_if_fail (pClient->pPrivate->sDbusObject != NULL);
    g_return_if_fail (pClient->pPrivate->sDbusName != NULL);

    if (pClient->pPrivate->pSessionBus == NULL)
    {
        if (pClient->pPrivate->pSessionBusCancel == NULL)
        {
            pClient->pPrivate->pSessionBusCancel = g_cancellable_new ();
            g_bus_get (G_BUS_TYPE_SESSION, pClient->pPrivate->pSessionBusCancel, menuClientOnSessionBusReady, pClient);
        }

        return;
    }

    if (pClient->pPrivate->pMenuProxy == NULL)
    {
        if (pClient->pPrivate->pMenuProxyCancel == NULL)
        {
            pClient->pPrivate->pMenuProxyCancel = g_cancellable_new ();
            g_dbus_proxy_new (pClient->pPrivate->pSessionBus, G_DBUS_PROXY_FLAGS_DO_NOT_AUTO_START, m_pDbusMenuInterfaceInfo, pClient->pPrivate->sDbusName, pClient->pPrivate->sDbusObject, "com.canonical.dbusmenu", pClient->pPrivate->pMenuProxyCancel, menuClientOnMenuProxyBuilt, pClient);
        }
    }
}

static void menuClientSetProperty (GObject *pObject, guint nId, const GValue *pValue, GParamSpec *pSpec G_GNUC_UNUSED)
{
    MenuClientPrivate *pPrivate = MENU_CLIENT (pObject)->pPrivate;

    switch (nId)
    {
        case MENU_CLIENT_PROPERTY_DBUS_NAME:
        {
            const gchar *sName = g_value_get_string (pValue);
            gboolean bName = g_dbus_is_name (sName);
            g_return_if_fail (bName);
            pPrivate->sDbusName = g_value_dup_string (pValue);

            if (pPrivate->sDbusName != NULL && pPrivate->sDbusObject != NULL)
            {
                menuClientBuildMenuProxies (MENU_CLIENT (pObject));
            }

            break;
        }
        case MENU_CLIENT_PROPERTY_DBUS_OBJECT:
        {
            const gchar *sObject = g_value_get_string (pValue);
            gboolean bPath = g_variant_is_object_path (sObject);
            g_return_if_fail (bPath);
            pPrivate->sDbusObject = g_value_dup_string (pValue);

            if (pPrivate->sDbusName != NULL && pPrivate->sDbusObject != NULL)
            {
                menuClientBuildMenuProxies (MENU_CLIENT (pObject));
            }

            break;
        }
        case MENU_CLIENT_PROPERTY_GROUP_EVENTS:
        {
            pPrivate->bGroulEventsVariant = g_value_get_boolean (pValue);

            break;
        }
        default:
        {
            g_warning ("Unknown property %d.", nId);

            return;
        }
    }
}

static void menuClientGetProperty (GObject *pObject, guint nId, GValue *pValue, GParamSpec *pSpec G_GNUC_UNUSED)
{
    MenuClientPrivate *pPrivate = MENU_CLIENT (pObject)->pPrivate;

    switch (nId)
    {
        case MENU_CLIENT_PROPERTY_DBUS_NAME:
        {
            g_value_set_string (pValue, pPrivate->sDbusName);

            break;
        }
        case MENU_CLIENT_PROPERTY_DBUS_OBJECT:
        {
            g_value_set_string (pValue, pPrivate->sDbusObject);

            break;
        }
        case MENU_CLIENT_PROPERTY_STATUS:
        {
            g_value_set_enum (pValue, pPrivate->eStatus);

            break;
        }
        case MENU_CLIENT_PROPERTY_TEXT_DIRECTION:
        {
            g_value_set_enum (pValue, pPrivate->eTextDirection);

            break;
        }
        case MENU_CLIENT_PROPERTY_GROUP_EVENTS:
        {
            g_value_set_boolean (pValue, pPrivate->bGroulEventsVariant);

            break;
        }
        default:
        {
            g_warning ("Unknown property %d.", nId);

            return;
        }
    }
}

static void menu_client_class_init (MenuClientClass *pClass)
{
    GObjectClass *pObjectClass = G_OBJECT_CLASS (pClass);
    pObjectClass->dispose = menuClientDispose;
    pObjectClass->finalize = menuClientFinalize;
    pObjectClass->set_property = menuClientSetProperty;
    pObjectClass->get_property = menuClientGetProperty;
    m_lMenuClientSignals[MENU_CLIENT_SIGNAL_LAYOUT_UPDATED] = g_signal_new ("layout-updated", G_TYPE_FROM_CLASS (pClass), G_SIGNAL_RUN_LAST, G_STRUCT_OFFSET (MenuClientClass, pLayoutUpdated), NULL, NULL, g_cclosure_marshal_VOID__VOID, G_TYPE_NONE, 0, G_TYPE_NONE);
    m_lMenuClientSignals[MENU_CLIENT_SIGNAL_ROOT_CHANGED] = g_signal_new ("root-changed", G_TYPE_FROM_CLASS (pClass), G_SIGNAL_RUN_LAST, G_STRUCT_OFFSET (MenuClientClass, pRootChanged), NULL, NULL, g_cclosure_marshal_VOID__OBJECT, G_TYPE_NONE, 1, G_TYPE_OBJECT);
    m_lMenuClientSignals[MENU_CLIENT_SIGNAL_NEW_MENU_ITEM] = g_signal_new ("new-menuitem", G_TYPE_FROM_CLASS (pClass), G_SIGNAL_RUN_LAST, G_STRUCT_OFFSET (MenuClientClass, pNewMenuItem), NULL, NULL, g_cclosure_marshal_VOID__OBJECT, G_TYPE_NONE, 1, G_TYPE_OBJECT);
    m_lMenuClientSignals[MENU_CLIENT_SIGNAL_ITEM_ACTIVATE] = g_signal_new ("item-activate", G_TYPE_FROM_CLASS (pClass), G_SIGNAL_RUN_LAST, G_STRUCT_OFFSET (MenuClientClass, pItemActivate), NULL, NULL, g_cclosure_marshal_generic, G_TYPE_NONE, 2, G_TYPE_OBJECT, G_TYPE_UINT);
    m_lMenuClientSignals[MENU_CLIENT_SIGNAL_EVENT_RESULT] = g_signal_new ("event-result", G_TYPE_FROM_CLASS (pClass), G_SIGNAL_RUN_LAST, G_STRUCT_OFFSET (MenuClientClass, pEventResult), NULL, NULL, g_cclosure_marshal_generic, G_TYPE_NONE, 5, G_TYPE_OBJECT, G_TYPE_STRING, G_TYPE_VARIANT, G_TYPE_UINT, G_TYPE_POINTER);
    m_lMenuClientSignals[MENU_CLIENT_SIGNAL_ICON_THEME_DIRS] = g_signal_new ("icon-theme-dirs-changed", G_TYPE_FROM_CLASS (pClass), G_SIGNAL_RUN_LAST, G_STRUCT_OFFSET (MenuClientClass, pIconThemeDirs), NULL, NULL, g_cclosure_marshal_generic, G_TYPE_NONE, 1, G_TYPE_POINTER);
    GParamSpec *pSpec = g_param_spec_string ("dbus-object", "DBus Object we represent", "The Object on the client that we're getting our data from.", NULL, G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);
    g_object_class_install_property (pObjectClass, MENU_CLIENT_PROPERTY_DBUS_OBJECT, pSpec);
    pSpec = g_param_spec_string ("dbus-name", "DBus Client we connect to", "Name of the DBus client we're connecting to.", NULL, G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);
    g_object_class_install_property (pObjectClass, MENU_CLIENT_PROPERTY_DBUS_NAME, pSpec);
    pSpec = g_param_spec_enum ("status", "Status of viewing the menus", "Whether the menus should be given special visuals", menuStatusGetType (), MENU_STATUS_NORMAL, G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);
    g_object_class_install_property (pObjectClass, MENU_CLIENT_PROPERTY_STATUS, pSpec);
    pSpec = g_param_spec_enum ("text-direction", "Direction text values have", "Signals which direction the default text direction is for the menus", textDirectionGetType (), TEXT_DIRECTION_NONE, G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);
    g_object_class_install_property (pObjectClass, MENU_CLIENT_PROPERTY_TEXT_DIRECTION, pSpec);
    pSpec = g_param_spec_boolean ("group-events", "Whether or not multiple events should be grouped", "Event grouping lowers the number of messages on DBus and will be set automatically based on the version to optimize traffic.  It can be disabled for testing or other purposes.", FALSE, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);
    g_object_class_install_property (pObjectClass, MENU_CLIENT_PROPERTY_GROUP_EVENTS, pSpec);

    if (m_pDbusMenuNodeInfo == NULL)
    {
        GError *pError = NULL;
        const char *sDbusMenuCleanXml =
        "<?xml version=\"1.0\"?>\n"
        "<node name=\"/\">\n"
        "    \n"
        "   <interface name=\"com.canonical.dbusmenu\">\n"
        "       \n"
        "\n"
        "\n"
        "       <property name=\"Version\" type=\"u\" access=\"read\">\n"
        "           \n"
        "       </property>\n"
        "\n"
        "       <property name=\"TextDirection\" type=\"s\" access=\"read\">\n"
        "           \n"
        "       </property>\n"
        "\n"
        "       <property name=\"Status\" type=\"s\" access=\"read\">\n"
        "           \n"
        "       </property>\n"
        "\n"
        "       <property name=\"IconThemePath\" type=\"as\" access=\"read\">\n"
        "           \n"
        "       </property>\n"
        "\n"
        "\n"
        "\n"
        "       <method name=\"GetLayout\">\n"
        "           \n"
        "           <arg type=\"i\" name=\"parentId\" direction=\"in\">\n"
        "               \n"
        "           </arg>\n"
        "           <arg type=\"i\" name=\"recursionDepth\" direction=\"in\">\n"
        "               \n"
        "           </arg>\n"
        "           <arg type=\"as\" name=\"propertyNames\" direction=\"in\">\n"
        "               \n"
        "           </arg>\n"
        "           <arg type=\"u\" name=\"revision\" direction=\"out\">\n"
        "               \n"
        "           </arg>\n"
        "           <arg type=\"(ia{sv}av)\" name=\"layout\" direction=\"out\">\n"
        "               \n"
        "           </arg>\n"
        "       </method>\n"
        "\n"
        "       <method name=\"GetGroupProperties\">\n"
        "           \n"
        "           <arg type=\"ai\" name=\"ids\" direction=\"in\">\n"
        "               \n"
        "           </arg>\n"
        "           <arg type=\"as\" name=\"propertyNames\" direction=\"in\">\n"
        "               \n"
        "           </arg>\n"
        "           <arg type=\"a(ia{sv})\" name=\"properties\" direction=\"out\">\n"
        "               \n"
        "           </arg>\n"
        "       </method>\n"
        "\n"
        "       <method name=\"GetProperty\">\n"
        "           \n"
        "           <arg type=\"i\" name=\"id\" direction=\"in\">\n"
        "               \n"
        "           </arg>\n"
        "           <arg type=\"s\" name=\"name\" direction=\"in\">\n"
        "               \n"
        "           </arg>\n"
        "           <arg type=\"v\" name=\"value\" direction=\"out\">\n"
        "               \n"
        "           </arg>\n"
        "       </method>\n"
        "\n"
        "       <method name=\"Event\">\n"
        "           \n"
        "           <arg type=\"i\" name=\"id\" direction=\"in\">\n"
        "               \n"
        "           </arg>\n"
        "           <arg type=\"s\" name=\"eventId\" direction=\"in\">\n"
        "               \n"
        "           </arg>\n"
        "           <arg type=\"v\" name=\"data\" direction=\"in\">\n"
        "               \n"
        "           </arg>\n"
        "           <arg type=\"u\" name=\"timestamp\" direction=\"in\">\n"
        "               \n"
        "           </arg>\n"
        "       </method>\n"
        "\n"
        "       <method name=\"EventGroup\">\n"
        "           \n"
        "           <arg type=\"a(isvu)\" name=\"events\" direction=\"in\">\n"
        "               \n"
        "           </arg>\n"
        "           <arg type=\"ai\" name=\"idErrors\" direction=\"out\">\n"
        "               \n"
        "           </arg>\n"
        "       </method>\n"
        "\n"
        "       <method name=\"AboutToShow\">\n"
        "           \n"
        "           <arg type=\"i\" name=\"id\" direction=\"in\">\n"
        "               \n"
        "           </arg>\n"
        "           <arg type=\"b\" name=\"needUpdate\" direction=\"out\">\n"
        "               \n"
        "           </arg>\n"
        "       </method>\n"
        "\n"
        "       <method name=\"AboutToShowGroup\">\n"
        "           \n"
        "           <arg type=\"ai\" name=\"ids\" direction=\"in\">\n"
        "               \n"
        "           </arg>\n"
        "           <arg type=\"ai\" name=\"updatesNeeded\" direction=\"out\">\n"
        "               \n"
        "           </arg>\n"
        "           <arg type=\"ai\" name=\"idErrors\" direction=\"out\">\n"
        "               \n"
        "           </arg>\n"
        "       </method>\n"
        "\n"
        "\n"
        "       <signal name=\"ItemsPropertiesUpdated\">\n"
        "           \n"
        "           <arg type=\"a(ia{sv})\" name=\"updatedProps\" direction=\"out\"/>\n"
        "           <arg type=\"a(ias)\" name=\"removedProps\" direction=\"out\"/>\n"
        "       </signal>\n"
        "       <signal name=\"LayoutUpdated\">\n"
        "           \n"
        "           <arg type=\"u\" name=\"revision\" direction=\"out\">\n"
        "               \n"
        "           </arg>\n"
        "           <arg type=\"i\" name=\"parent\" direction=\"out\">\n"
        "               \n"
        "           </arg>\n"
        "       </signal>\n"
        "       <signal name=\"ItemActivationRequested\">\n"
        "           \n"
        "           <arg type=\"i\" name=\"id\" direction=\"out\">\n"
        "               \n"
        "           </arg>\n"
        "           <arg type=\"u\" name=\"timestamp\" direction=\"out\">\n"
        "               \n"
        "           </arg>\n"
        "       </signal>\n"
        "\n"
        "\n"
        "\n"
        "   </interface>\n"
        "</node>\n"
        ;

        m_pDbusMenuNodeInfo = g_dbus_node_info_new_for_xml (sDbusMenuCleanXml, &pError);

        if (pError != NULL)
        {
            g_error ("Unable to parse DBusmenu Interface description: %s", pError->message);
            g_error_free (pError);
        }
    }

    if (m_pDbusMenuInterfaceInfo == NULL)
    {
        m_pDbusMenuInterfaceInfo = g_dbus_node_info_lookup_interface (m_pDbusMenuNodeInfo, "com.canonical.dbusmenu");

        if (m_pDbusMenuInterfaceInfo == NULL)
        {
            g_error ("Unable to find interface 'com.canonical.dbusmenu'");
        }
    }
}

static void menuClientDestroyTypeHandler (gpointer pUserData)
{
    TypeHandler *pTypeHandler = (TypeHandler *)pUserData;

    if (pTypeHandler->pDestroyCallback != NULL)
    {
        pTypeHandler->pDestroyCallback (pTypeHandler->pUserData);
    }

    g_free (pTypeHandler->sType);
    g_free (pTypeHandler);
}

static void menu_client_init (MenuClient *self)
{
    self->pPrivate = menu_client_get_instance_private (self);
    self->pPrivate->pRoot = NULL;
    self->pPrivate->sDbusObject = NULL;
    self->pPrivate->sDbusName = NULL;
    self->pPrivate->pSessionBus = NULL;
    self->pPrivate->pSessionBusCancel = NULL;
    self->pPrivate->pMenuProxy = NULL;
    self->pPrivate->pMenuProxyCancel = NULL;
    self->pPrivate->pLayoutCall = NULL;
    gchar *pLayoutProperties[7];
    pLayoutProperties[0] = "type";
    pLayoutProperties[1] = "label";
    pLayoutProperties[2] = "visible";
    pLayoutProperties[3] = "enabled";
    pLayoutProperties[4] = "children-display";
    pLayoutProperties[5] = "accessible-desc";
    pLayoutProperties[6] = NULL;
    self->pPrivate->pLayoutProperties = g_variant_new_strv ((const gchar* const*) pLayoutProperties, 6);
    g_variant_ref_sink (self->pPrivate->pLayoutProperties);
    self->pPrivate->nCurrentRevision = 0;
    self->pPrivate->nMyRevision = 0;
    self->pPrivate->nDbusProxy = 0;
    self->pPrivate->dTypeHandlers = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, menuClientDestroyTypeHandler);
    self->pPrivate->nDelayedIdle = 0;
    self->pPrivate->lDelayedProperties = g_array_new (TRUE, FALSE, sizeof (gchar*));
    self->pPrivate->lDelayedPropertyListeners = g_array_new (FALSE, FALSE, sizeof (PropertiesListener));
    self->pPrivate->eTextDirection = TEXT_DIRECTION_NONE;
    self->pPrivate->eStatus = MENU_STATUS_NORMAL;
    self->pPrivate->lIconDirectories = NULL;
    self->pPrivate->bGroulEventsVariant = FALSE;
    self->pPrivate->nEventIdle = 0;
    self->pPrivate->lEventsToGo = NULL;
    self->pPrivate->nProcessAboutToShowIdle = 0;
    self->pPrivate->lAboutToShowQueue = NULL;
}

static MenuItem* menuClientGetRoot (MenuClient *pClient)
{
    g_return_val_if_fail (IS_MENU_CLIENT (pClient), NULL);

    return pClient->pPrivate->pRoot;
}

static gboolean menuClientAddTypeHandler (MenuClient *pClient, const gchar *sType, MenuClientTypeHandler pNewFunction)
{
    g_return_val_if_fail (IS_MENU_CLIENT (pClient), FALSE);
    g_return_val_if_fail (sType != NULL, FALSE);

    if (pClient->pPrivate->dTypeHandlers == NULL)
    {
        g_warning ("Type handlers hashtable not built");

        return FALSE;
    }

    gpointer pValue = g_hash_table_lookup (pClient->pPrivate->dTypeHandlers, sType);

    if (pValue != NULL)
    {
        g_warning ("Type '%s' already had a registered handler.", sType);

        return FALSE;
    }

    TypeHandler *pTypeHandler = g_new0 (TypeHandler, 1);
    pTypeHandler->pClient = pClient;
    pTypeHandler->pCallback = pNewFunction;
    pTypeHandler->pDestroyCallback = NULL;
    pTypeHandler->pUserData = NULL;
    pTypeHandler->sType = g_strdup (sType);
    g_hash_table_insert (pClient->pPrivate->dTypeHandlers, g_strdup (sType), pTypeHandler);

    return TRUE;
}

static void gtkMenuClientGetMenuItemShortcut (MenuItem *pMenuItem, guint *pKey, GdkModifierType *pModifiers)
{
    guint nDummyKey;
    GdkModifierType eDummyModifier;

    if (pKey == NULL)
    {
        pKey = &nDummyKey;
    }

    if (pModifiers == NULL)
    {
        pModifiers = &eDummyModifier;
    }

    *pKey = 0;
    *pModifiers = 0;
    g_return_if_fail (IS_MENU_ITEM (pMenuItem));
    GVariant *pWrapper = menuItemGetPropertyVariant (pMenuItem, "shortcut");

    if (pWrapper == NULL)
    {
        return;
    }

    gsize nChildren = g_variant_n_children (pWrapper);

    if (nChildren != 1)
    {
        g_warning ("Unable to parse shortcut, too many keys");

        return;
    }

    GVariant *pChild = g_variant_get_child_value (pWrapper, 0);
    GVariantIter cIterator;
    g_variant_iter_init (&cIterator, pChild);
    gchar *sString;

    while (g_variant_iter_loop (&cIterator, "s", &sString))
    {
        gint nCompareControl = g_strcmp0 (sString, "Control");

        if (nCompareControl == 0)
        {
            *pModifiers |= GDK_CONTROL_MASK;
        }

        gint nCompareAlt = g_strcmp0 (sString, "Alt");

        if (nCompareAlt == 0)
        {
            *pModifiers |= GDK_MOD1_MASK;
        }

        gint nCompareShift = g_strcmp0 (sString, "Shift");

        if (nCompareShift == 0)
        {
            *pModifiers |= GDK_SHIFT_MASK;
        }

        gint nCompareSuper = g_strcmp0 (sString, "Super");

        if (nCompareSuper == 0)
        {
            *pModifiers |= GDK_SUPER_MASK;
        }

        gboolean bModifier = (nCompareControl == 0 || nCompareAlt == 0 || nCompareShift == 0 || nCompareSuper == 0);

        if (!bModifier)
        {
            GdkModifierType eTempModifier;
            gtk_accelerator_parse (sString, pKey, &eTempModifier);
        }
    }

    g_variant_unref (pChild);
}

static GtkMenuItem* gtkMenuClientGetMenuItem (GtkMenuClient *pClient, MenuItem *pItem)
{
    g_return_val_if_fail (IS_GTK_MENU_CLIENT (pClient), NULL);
    g_return_val_if_fail (IS_MENU_ITEM (pItem), NULL);
    gpointer pData = g_object_get_data (G_OBJECT (pItem), "dbusmenugtk-data-gtkmenuitem");

    if (pData == NULL)
    {
        return NULL;
    }

    return GTK_MENU_ITEM (pData);
}

static void gtkMenuClientClearMenuItemShortcut (MenuItem *pMenuItem, gpointer pUserData)
{
    GtkMenuClient *pClient = GTK_MENU_CLIENT (pUserData);
    GtkMenuItem *pGtkMenuItem = gtkMenuClientGetMenuItem (pClient, pMenuItem);
    guint nKey = 0;
    GdkModifierType eModifiers = 0;
    gtkMenuClientGetMenuItemShortcut (pMenuItem, &nKey, &eModifiers);

    if (nKey)
    {
        gtk_widget_remove_accelerator (GTK_WIDGET (pGtkMenuItem), pClient->pPrivate->pAccelGroup, nKey, eModifiers);
    }
}

static void gtkMenuClientRemoveThemeDirectories (GtkIconTheme *pTheme, GStrv lDirectories)
{
    for (gint nDir = 0; lDirectories[nDir] != NULL; nDir++)
    {
        gint nCount = GPOINTER_TO_INT (g_hash_table_lookup (m_dThemeDirectories, lDirectories[nDir]));

        if (nCount > 1)
        {
            nCount--;
            g_hash_table_insert (m_dThemeDirectories, g_strdup (lDirectories[nDir]), GINT_TO_POINTER (nCount));

            continue;
        }

        gboolean bRemoved = g_hash_table_remove (m_dThemeDirectories, lDirectories[nDir]);

        if (!bRemoved)
        {
            g_warning ("Unref'd a directory that wasn't in the theme dir hash table.");

            continue;
        }

        gchar **lPaths = NULL;
        gint nPathCount = 0;
        gtk_icon_theme_get_search_path (pTheme, &lPaths, &nPathCount);
        gboolean bFound = FALSE;

        for (gint nPath = 0; nPath < nPathCount; nPath++)
        {
            if (bFound)
            {
                lPaths[nPath - 1] = lPaths[nPath];
            }
            else
            {
                gint nComparison = g_strcmp0 (lPaths[nPath], lDirectories[nDir]);

                if (nComparison == 0)
                {
                    bFound = TRUE;
                    g_free (lPaths[nPath]);
                }
            }
        }

        if (bFound)
        {
            lPaths[nPathCount - 1] = NULL;
            gtk_icon_theme_set_search_path (pTheme, (const gchar**) lPaths, nPathCount - 1);
        }

        g_strfreev (lPaths);
    }
}

static void gtkMenuClientDispose (GObject *pObject)
{
    MenuItem *pRoot = menuClientGetRoot (MENU_CLIENT (pObject));
    GtkMenuClientPrivate *pPrivate = GTK_MENU_CLIENT (pObject)->pPrivate;

    if (pRoot != NULL)
    {
        menuItemForeach (pRoot, gtkMenuClientClearMenuItemShortcut, pObject);
    }

    g_clear_object (&pPrivate->pAccelGroup);

    if (pPrivate->lOldThemeDirectories != NULL)
    {
        GtkIconTheme *pTheme = gtk_icon_theme_get_default ();
        gtkMenuClientRemoveThemeDirectories (pTheme, pPrivate->lOldThemeDirectories);
        g_strfreev (pPrivate->lOldThemeDirectories);
        pPrivate->lOldThemeDirectories = NULL;
    }

    if (m_dThemeDirectories != NULL)
    {
        g_hash_table_unref (m_dThemeDirectories);
    }
    else
    {
        g_assert_not_reached ();
    }

    G_OBJECT_CLASS (gtk_menu_client_parent_class)->dispose (pObject);
}

static void gtkMenuClientFinalize (GObject *pObject)
{
    G_OBJECT_CLASS (gtk_menu_client_parent_class)->finalize (pObject);
}

static void gtk_menu_client_class_init (GtkMenuClientClass *pClass)
{
    GObjectClass *pObjectClass = G_OBJECT_CLASS (pClass);
    pObjectClass->dispose = gtkMenuClientDispose;
    pObjectClass->finalize = gtkMenuClientFinalize;
}

static void gtkMenuClientOnThemeDirectoriesChanged (MenuClient *pClient, GStrv lThemeDirectories, gpointer pUserData G_GNUC_UNUSED)
{
    GtkMenuClientPrivate *pPrivate = GTK_MENU_CLIENT (pClient)->pPrivate;
    GtkIconTheme *pTheme = gtk_icon_theme_get_default ();

    if (lThemeDirectories != NULL)
    {
        for (gint nDir = 0; lThemeDirectories[nDir] != NULL; nDir++)
        {
            gint nCount = GPOINTER_TO_INT (g_hash_table_lookup (m_dThemeDirectories, lThemeDirectories[nDir]));

            if (nCount != 0)
            {
                nCount++;
            }
            else
            {
                gtk_icon_theme_append_search_path (pTheme, lThemeDirectories[nDir]);
                g_debug ("\tAppending search path: %s", lThemeDirectories[nDir]);
                nCount = 1;
            }

            g_hash_table_insert (m_dThemeDirectories, g_strdup (lThemeDirectories[nDir]), GINT_TO_POINTER (nCount));
        }
    }

    if (pPrivate->lOldThemeDirectories != NULL)
    {
        gtkMenuClientRemoveThemeDirectories (pTheme, pPrivate->lOldThemeDirectories);
        g_strfreev (pPrivate->lOldThemeDirectories);
        pPrivate->lOldThemeDirectories = NULL;
    }

    if (lThemeDirectories != NULL)
    {
        pPrivate->lOldThemeDirectories = g_strdupv (lThemeDirectories);
    }
}

static gboolean gtkMenuClientIsMenuItemActivating (MenuItem *pMenuItem)
{
    gpointer pData = g_object_get_data (G_OBJECT (pMenuItem), "dbusmenugtk-data-activating");

    return GPOINTER_TO_INT (pData);
}

static void gtkMenuClientStopMenuItemActivation (MenuItem *pMenuItem)
{
    gboolean bActivating = gtkMenuClientIsMenuItemActivating (pMenuItem);

    if (!bActivating)
    {
        return;
    }

    g_object_set_data (G_OBJECT (pMenuItem), "dbusmenugtk-data-activating", GINT_TO_POINTER (FALSE));
    MenuItem *pParent = menuItemGetParent (pMenuItem);

    while (menuItemGetParent (pParent) != NULL && gtkMenuClientIsMenuItemActivating (pParent))
    {
        g_object_set_data (G_OBJECT (pParent), "dbusmenugtk-data-activating", GINT_TO_POINTER (FALSE));
        gboolean bShouldClose = FALSE;
        guint nId = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (pParent), "dbusmenugtk-data-idle-close-id"));

        if (nId > 0)
        {
            g_object_set_data (G_OBJECT (pParent), "dbusmenugtk-data-idle-close-id", GINT_TO_POINTER (0));
            bShouldClose = TRUE;
        }

        gboolean bDelayed = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (pMenuItem), "dbusmenugtk-data-delayed-close"));

        if (bDelayed)
        {
            g_object_set_data (G_OBJECT (pMenuItem), "dbusmenugtk-data-delayed-close", GINT_TO_POINTER (FALSE));
            bShouldClose = TRUE;
        }

        if (bShouldClose)
        {
            guint32 nTime = gtk_get_current_event_time ();
            menuItemHandleEvent (pParent, "closed", NULL, nTime);
        }

        pParent = menuItemGetParent (pParent);
    }
}

static void gtkMenuClientOnEventResult (MenuClient *pClient G_GNUC_UNUSED, MenuItem *pMenuItem, const gchar *sEvent, GVariant *pVariant G_GNUC_UNUSED, guint nTimestamp G_GNUC_UNUSED, GError *pError G_GNUC_UNUSED)
{
    gint nCompareClicked = g_strcmp0 (sEvent, "clicked");

    if (nCompareClicked == 0)
    {
        gtkMenuClientStopMenuItemActivation (pMenuItem);
    }
}

static void gtkMenuClientOnNewMenuItem (MenuClient *pClient G_GNUC_UNUSED, MenuItem *pMenuItem G_GNUC_UNUSED, gpointer pUserData G_GNUC_UNUSED)
{
    g_warning ("Got new menuitem signal, which means they want something that I simply don't have.");
}

static void gtkMenuClientActivateMenuShell (GtkMenuShell *pMenuShell)
{
    if (pMenuShell == NULL)
    {
        return;
    }

    if (GTK_IS_MENU (pMenuShell))
    {
        GtkWidget *pAttach = gtk_menu_get_attach_widget (GTK_MENU (pMenuShell));

        if (pAttach != NULL)
        {
            GtkWidget *pParent = gtk_widget_get_parent (GTK_WIDGET (pAttach));

            if (pParent != NULL)
            {
                if (GTK_IS_MENU (pParent))
                {
                    gtkMenuClientActivateMenuShell (GTK_MENU_SHELL (pParent));
                }

                gtk_menu_shell_select_item (GTK_MENU_SHELL (pParent), pAttach);
            }
        }
    }
}

static void gtkMenuClientOnItemActivate (MenuClient *pClient G_GNUC_UNUSED, MenuItem *pMenuItem, guint nTimestamp G_GNUC_UNUSED, gpointer pUserData G_GNUC_UNUSED)
{
    gpointer pMenu = g_object_get_data (G_OBJECT (pMenuItem), "dbusmenugtk-data-gtkmenu");

    if (pMenu == NULL)
    {
        g_warning ("Activated menu item doesn't have a menu?  ID: %d", menuItemGetId (pMenuItem));

        return;
    }

    gtkMenuClientActivateMenuShell (GTK_MENU_SHELL (pMenu));
    gtk_menu_shell_select_first (GTK_MENU_SHELL (pMenu), FALSE);
}

static GtkMenu* gtkMenuClientGetSubmenu (GtkMenuClient *pClient, MenuItem *pItem)
{
    g_return_val_if_fail (IS_GTK_MENU_CLIENT (pClient), NULL);
    g_return_val_if_fail (IS_MENU_ITEM (pItem), NULL);

    gpointer pData = g_object_get_data (G_OBJECT (pItem), "dbusmenugtk-data-gtkmenu");

    if (pData == NULL)
    {
        return NULL;
    }

    return GTK_MENU (pData);
}

static void gtkMenuClientRefreshMenuItemShortcut (GtkMenuClient *pClient, MenuItem *pMenuItem)
{
    g_return_if_fail (IS_GTK_MENU_CLIENT (pClient));
    g_return_if_fail (IS_MENU_ITEM (pMenuItem));

    gboolean bHasShortcut = menuItemHasProperty (pMenuItem, "shortcut");

    if (!bHasShortcut)
    {
        return;
    }

    guint nKey = 0;
    GdkModifierType eModifiers = 0;
    gtkMenuClientGetMenuItemShortcut (pMenuItem, &nKey, &eModifiers);

    if (nKey == 0)
    {
        return;
    }

    GtkMenuItem *pGtkMenuItem = gtkMenuClientGetMenuItem (pClient, pMenuItem);

    if (pGtkMenuItem == NULL)
    {
        return;
    }

    const gchar *sAccelPath = gtk_menu_item_get_accel_path (pGtkMenuItem);

    if (sAccelPath != NULL)
    {
        gtk_accel_map_change_entry (sAccelPath, nKey, eModifiers, TRUE);
    }
    else
    {
        gint nMenuItemId = menuItemGetId (pMenuItem);
        gchar *sGeneratedAccelPath = g_strdup_printf ("<Appmenus>/Generated/%X/%d", GPOINTER_TO_UINT (pClient), nMenuItemId);
        gtk_accel_map_add_entry (sGeneratedAccelPath, nKey, eModifiers);
        gtk_widget_set_accel_path (GTK_WIDGET (pGtkMenuItem), sGeneratedAccelPath, pClient->pPrivate->pAccelGroup);
        g_free (sGeneratedAccelPath);
    }

    GtkMenu *pSubmenu = gtkMenuClientGetSubmenu (pClient, pMenuItem);

    if (pSubmenu != NULL)
    {
        gtk_menu_set_accel_group (pSubmenu, pClient->pPrivate->pAccelGroup);
    }

    gtk_widget_add_accelerator (GTK_WIDGET (pGtkMenuItem), "activate", pClient->pPrivate->pAccelGroup, nKey, eModifiers, GTK_ACCEL_VISIBLE);
}

static gboolean gtkMenuClientOnMenuItemPressed (GtkMenuItem *pGtkMenuItem, MenuItem *pMenuItem)
{
    GtkWidget *pSubmenu = gtk_menu_item_get_submenu (pGtkMenuItem);

    if (pSubmenu == NULL)
    {
        MenuItem *pParent = pMenuItem;

        do
        {
            g_object_set_data (G_OBJECT (pParent), "dbusmenugtk-data-activating", GINT_TO_POINTER (TRUE));
            pParent = menuItemGetParent (pParent);
        }
        while (pParent != NULL);

        GVariant *pVariant = g_variant_new ("i", 0);
        guint nTimestamp = gtk_get_current_event_time ();
        menuItemHandleEvent (pMenuItem, "clicked", pVariant, nTimestamp);
    }
    else
    {
        menuItemSendAboutToShow (pMenuItem, NULL, NULL);
    }

    return TRUE;
}

static void gtkMenuClientSetMenuItemVisibility (MenuItem *pMenuItem, GtkMenuItem *pGtkMenuItem, GVariant *pValue)
{
    gboolean bVisible = TRUE;

    if (pValue != NULL)
    {
        bVisible = menuItemGetBooleanProperty (pMenuItem, "visible");
    }

    if (bVisible)
    {
        gtk_widget_show (GTK_WIDGET (pGtkMenuItem));
    }
    else
    {
        gtk_widget_hide (GTK_WIDGET (pGtkMenuItem));
    }
}

static void gtkMenuClientSetMenuItemSensitivity (MenuItem *pMenuItem, GtkMenuItem *pGtkMenuItem, GVariant *pValue)
{
    gboolean bSensitive = TRUE;

    if (pValue != NULL)
    {
        bSensitive = menuItemGetBooleanProperty (pMenuItem, "enabled");
    }

    gtk_widget_set_sensitive (GTK_WIDGET (pGtkMenuItem), bSensitive);
}

static void gtkMenuClientProcessToggleType (MenuItem *pMenuItem G_GNUC_UNUSED, GtkMenuItem *pGtkMenuItem, GVariant *pVariant)
{
    if (!IS_GENERIC_MENU_ITEM (pGtkMenuItem))
    {
        return;
    }

    if (pVariant == NULL)
    {
        return;
    }

    MenuItemCheckType eCheckType = MENU_ITEM_CHECK_TYPE_NONE;

    if (pVariant != NULL)
    {
        const gchar *sValue = g_variant_get_string (pVariant, NULL);
        gint nCheckComparison = g_strcmp0 (sValue, "checkmark");

        if (nCheckComparison == 0)
        {
            eCheckType = MENU_ITEM_CHECK_TYPE_CHECKBOX;
        }
        else
        {
            gint nRadioComparison = g_strcmp0 (sValue, "radio");

            if (nRadioComparison == 0)
            {
                eCheckType = MENU_ITEM_CHECK_TYPE_RADIO;
            }
        }
    }

    GenericMenuItem *pItem = GENERIC_MENU_ITEM (pGtkMenuItem);

    if (pItem->pPrivate->eCheckType != eCheckType)
    {
        pItem->pPrivate->eCheckType = eCheckType;
        AtkObject *pAccessible = gtk_widget_get_accessible (GTK_WIDGET (pItem));

        switch (eCheckType)
        {
            case MENU_ITEM_CHECK_TYPE_NONE:
            {
                if (pAccessible != NULL)
                {
                    atk_object_set_role (pAccessible, ATK_ROLE_MENU_ITEM);
                }

                break;
            }
            case MENU_ITEM_CHECK_TYPE_CHECKBOX:
            {
                gtk_check_menu_item_set_draw_as_radio (GTK_CHECK_MENU_ITEM (pItem), FALSE);

                if (pAccessible != NULL)
                {
                    atk_object_set_role (pAccessible, ATK_ROLE_CHECK_MENU_ITEM);
                }

                break;
            }
            case MENU_ITEM_CHECK_TYPE_RADIO:
            {
                gtk_check_menu_item_set_draw_as_radio (GTK_CHECK_MENU_ITEM (pItem), TRUE);

                if (pAccessible != NULL)
                {
                    atk_object_set_role (pAccessible, ATK_ROLE_RADIO_MENU_ITEM);
                }

                break;
            }
            default:
            {
                g_warning ("Generic Menuitem invalid check type: %d", eCheckType);

                return;
            }
        }

        gtk_widget_queue_draw (GTK_WIDGET (pItem));
    }
}

static void gtkMenuClientProcessToggleState (MenuItem *pMenuItem G_GNUC_UNUSED, GtkMenuItem *pGtkMenuItem, GVariant *pVariant)
{
    if (!IS_GENERIC_MENU_ITEM (pGtkMenuItem))
    {
        return;
    }

    MenuItemState eState = MENU_ITEM_STATE_UNCHECKED;

    if (pVariant != NULL)
    {
        int nToggleState = g_variant_get_int32 (pVariant);

        if (nToggleState == 1)
        {
            eState = MENU_ITEM_STATE_CHECKED;
        }
        else if (nToggleState == -1)
        {
            eState = MENU_ITEM_STATE_INDETERMINATE;
        }
    }

    GenericMenuItem *pItem = GENERIC_MENU_ITEM (pGtkMenuItem);

    if (pItem->pPrivate->eState != eState)
    {
        pItem->pPrivate->eState = eState;
        GtkCheckMenuItem *pCheckItem = GTK_CHECK_MENU_ITEM (pItem);
        gboolean bGoalActive = FALSE;

        switch (eState)
        {
            case MENU_ITEM_STATE_UNCHECKED:
            {
                bGoalActive = FALSE;
                gtk_check_menu_item_set_inconsistent (pCheckItem, FALSE);

                break;
            }
            case MENU_ITEM_STATE_CHECKED:
            {
                bGoalActive = TRUE;
                gtk_check_menu_item_set_inconsistent (pCheckItem, FALSE);

                break;
            }
            case MENU_ITEM_STATE_INDETERMINATE:
            {
                bGoalActive = TRUE;
                gtk_check_menu_item_set_inconsistent (pCheckItem, TRUE);

                break;
            }
            default:
            {
                g_warning ("Generic Menuitem invalid check state: %d", eState);

                return;
            }
        }

        gboolean bActive = gtk_check_menu_item_get_active (pCheckItem);

        if (bGoalActive != bActive && m_pParentMenuItemActivate != NULL)
        {
            m_pParentMenuItemActivate (GTK_MENU_ITEM (pCheckItem));
        }
    }
}

static gboolean gtkMenuClientCloseMenuItemInIdle (MenuItem *pMenuItem)
{
    gboolean bActivating = gtkMenuClientIsMenuItemActivating (pMenuItem);

    if (!bActivating)
    {
        guint32 nTime = gtk_get_current_event_time ();
        menuItemHandleEvent (pMenuItem, "closed", NULL, nTime);
    }
    else
    {
        g_object_set_data (G_OBJECT (pMenuItem), "dbusmenugtk-data-delayed-close", GINT_TO_POINTER (TRUE));
    }

    g_object_set_data (G_OBJECT (pMenuItem), "dbusmenugtk-data-idle-close-id", GINT_TO_POINTER (0));

    return FALSE;
}

static void gtkMenuClientCancelIdleClose (gpointer pData)
{
    guint nId = GPOINTER_TO_INT (pData);

    if (nId > 0)
    {
        g_source_remove (nId);
    }
}

static void gtkMenuClientOnSubmenuVisibilityChanged (GtkWidget *pMenu, GParamSpec *pSpec G_GNUC_UNUSED, MenuItem *pMenuItem)
{
    gboolean bVisible = gtk_widget_get_visible (pMenu);

    if (bVisible)
    {
        gtkMenuClientStopMenuItemActivation (pMenuItem);
        guint32 nTime = gtk_get_current_event_time ();
        menuItemHandleEvent (pMenuItem, "opened", NULL, nTime);
    }
    else
    {
        guint nId = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (pMenuItem), "dbusmenugtk-data-idle-close-id"));

        if (nId == 0)
        {
            nId = g_idle_add ((GSourceFunc) gtkMenuClientCloseMenuItemInIdle, pMenuItem);
            g_object_set_data_full (G_OBJECT (pMenuItem), "dbusmenugtk-data-idle-close-id", GINT_TO_POINTER (nId), gtkMenuClientCancelIdleClose);
        }
    }
}

static void gtkMenuClientProcessSubmenu (MenuItem *pMenuItem, GtkMenuItem *pGtkMenuItem, GVariant *pVariant, GtkMenuClient *pGtkMenuClient G_GNUC_UNUSED)
{
    const gchar *sSubmenu = NULL;

    if (pVariant != NULL)
    {
        sSubmenu = g_variant_get_string (pVariant, NULL);
    }

    gint nCompareSubmenu =  g_strcmp0 (sSubmenu, "submenu");

    if (nCompareSubmenu != 0)
    {
        gpointer pMenu = g_object_get_data (G_OBJECT (pMenuItem), "dbusmenugtk-data-gtkmenu");

        if (pMenu != NULL)
        {
            g_warning ("The child-display variable is set to '%s' but there's a menu, odd?", sSubmenu);
        }
    }
    else
    {
        GtkMenu *pMenu = GTK_MENU (gtk_menu_new ());
        g_object_ref_sink (pMenu);
        g_object_set_data_full (G_OBJECT (pMenuItem), "dbusmenugtk-data-gtkmenu", pMenu, g_object_unref);
        gtk_menu_item_set_submenu (pGtkMenuItem, GTK_WIDGET (pMenu));
        g_signal_connect (pMenu, "notify::visible", G_CALLBACK (gtkMenuClientOnSubmenuVisibilityChanged), pMenuItem);
    }
}

static void gtkMenuClientProcessDisposition (MenuItem *pMenuItem G_GNUC_UNUSED, GtkMenuItem *pGtkMenuItem, GVariant *pVariant, GtkMenuClient *pGtkMenuClient G_GNUC_UNUSED)
{
    if (!IS_GENERIC_MENU_ITEM (pGtkMenuItem))
    {
        return;
    }

    const gchar *sNick = g_variant_get_string (pVariant, NULL);
    GType nDispositionType = menuItemDispositionGetType ();
    GTypeClass *pTypeClass = g_type_class_ref (nDispositionType);
    GEnumClass *pEnumClass = G_ENUM_CLASS (pTypeClass);

    if (pEnumClass == NULL)
    {
        return;
    }

    MenuItemDisposition eDisposition = 0;
    GEnumValue *pEnumValue = g_enum_get_value_by_nick (pEnumClass, sNick);

    if (pEnumValue != NULL)
    {
        eDisposition = pEnumValue->value;
    }

    g_type_class_unref (pEnumClass);
    GenericMenuItem *pItem = GENERIC_MENU_ITEM (pGtkMenuItem);

    if (pItem->pPrivate->eDisposition != eDisposition)
    {
        pItem->pPrivate->eDisposition = eDisposition;
        genericMenuItemSetLabel (GTK_MENU_ITEM (pItem), pItem->pPrivate->sLabelText);
    }
}

static void gtkMenuClientProcessAccessibleDescription (MenuItem *pMenuItem, GtkMenuItem *pGtkMenuItem, GVariant *pVariant, GtkMenuClient *pGtkMenuClient G_GNUC_UNUSED)
{
    AtkObject *pAccessible = gtk_widget_get_accessible (GTK_WIDGET (pGtkMenuItem));

    if (pAccessible == NULL)
    {
        return;
    }

    if (pVariant != NULL)
    {
        const gchar *sName = NULL;
        sName = g_variant_get_string (pVariant, NULL);
        atk_object_set_name (pAccessible, sName);
    }
    else
    {
        const gchar *sLabel = menuItemGetProperty (pMenuItem, "label");

        if (sLabel != NULL)
        {
            GRegex *pRegex = g_regex_new ("_", 0, 0, NULL);
            gchar *sName = g_regex_replace_literal (pRegex, sLabel, -1, 0, "", 0, NULL);
            g_regex_unref (pRegex);
            atk_object_set_name (pAccessible, sName);
            g_free (sName);
        }
    }
}

static void gtkMenuClientOnMenuItemPropertyChanged (MenuItem *pMenuItem, gchar *sProperty, GVariant *pVariant, GtkMenuClient *pGtkMenuClient)
{
    GtkMenuItem *pGtkMenuItem = gtkMenuClientGetMenuItem (pGtkMenuClient, pMenuItem);
    gint nComparison = g_strcmp0 (sProperty, "label");

    if (!nComparison)
    {
        gtk_menu_item_set_label (pGtkMenuItem, pVariant == NULL ? NULL : g_variant_get_string (pVariant, NULL));
    }

    nComparison = g_strcmp0 (sProperty, "visible");

    if (!nComparison)
    {
        gtkMenuClientSetMenuItemVisibility (pMenuItem, pGtkMenuItem, pVariant);
    }

    nComparison = g_strcmp0 (sProperty, "enabled");

    if (!nComparison)
    {
        gtkMenuClientSetMenuItemSensitivity (pMenuItem, pGtkMenuItem, pVariant);
    }

    nComparison = g_strcmp0 (sProperty, "toggle-type");

    if (!nComparison)
    {
        gtkMenuClientProcessToggleType (pMenuItem, pGtkMenuItem, pVariant);
    }

    nComparison = g_strcmp0 (sProperty, "toggle-state");

    if (!nComparison)
    {
        gtkMenuClientProcessToggleState (pMenuItem, pGtkMenuItem, pVariant);
    }

    nComparison = g_strcmp0 (sProperty, "children-display");

    if (!nComparison)
    {
        gtkMenuClientProcessSubmenu (pMenuItem, pGtkMenuItem, pVariant, pGtkMenuClient);
    }

    nComparison = g_strcmp0 (sProperty, "disposition");

    if (!nComparison)
    {
        gtkMenuClientProcessDisposition (pMenuItem, pGtkMenuItem, pVariant, pGtkMenuClient);
    }

    nComparison = g_strcmp0 (sProperty, "accessible-desc");

    if (!nComparison)
    {
        gtkMenuClientProcessAccessibleDescription (pMenuItem, pGtkMenuItem, pVariant, pGtkMenuClient);
    }

    nComparison = g_strcmp0 (sProperty, "shortcut");

    if (!nComparison)
    {
        gtkMenuClientRefreshMenuItemShortcut (pGtkMenuClient, pMenuItem);
    }
}

static void gtkMenuClientDestroyGenericMenuItem (GtkMenuItem *pGtkMenuItem)
{
    gtk_widget_destroy (GTK_WIDGET (pGtkMenuItem));
    g_object_unref (G_OBJECT (pGtkMenuItem));
}

static void gtkMenuClientOnChildAdded (MenuItem *pMenuItem, MenuItem *pChild, guint nPosition, GtkMenuClient *pGtkMenuClient)
{
    if (menuItemIsRoot (pMenuItem))
    {
        return;
    }

    const gchar *sType = menuItemGetProperty (pMenuItem, "type");
    gint nCompareSeparator = g_strcmp0 (sType, "separator");

    if (nCompareSeparator == 0)
    {
        return;
    }

    gpointer pMenu = g_object_get_data (G_OBJECT (pMenuItem), "dbusmenugtk-data-gtkmenu");

    if (pMenu == NULL)
    {
        g_warning ("Children but no menu, someone's been naughty with their 'children-display' property: '%s'", menuItemGetProperty (pMenuItem, "children-display"));

        return;
    }

    GtkMenuItem *pChildMenuItem = gtkMenuClientGetMenuItem (pGtkMenuClient, pChild);
    gtk_menu_shell_insert (GTK_MENU_SHELL (pMenu), GTK_WIDGET (pChildMenuItem), nPosition);
}

static void gtkMenuClientOnChildRemoved (MenuItem *pMenuItem, MenuItem *pChild G_GNUC_UNUSED, GtkMenuClient *pGtkMenuClient G_GNUC_UNUSED)
{
    gboolean bRoot = menuItemIsRoot (pMenuItem);

    if (bRoot)
    {
        return;
    }

    GList *lChildren = menuItemGetChildren (pMenuItem);
    guint nLength = g_list_length (lChildren);

    if (nLength == 0)
    {
        gpointer pMenu = g_object_get_data (G_OBJECT (pMenuItem), "dbusmenugtk-data-gtkmenu");

        if (pMenu != NULL)
        {
            gtk_widget_destroy (GTK_WIDGET (pMenu));
            g_object_steal_data (G_OBJECT (pMenuItem), "dbusmenugtk-data-gtkmenu");
        }
    }
}

static void gtkMenuClientOnChildMoved (MenuItem *pMenuItem, MenuItem *pChild, guint nNewPosition G_GNUC_UNUSED, guint nOldPosition G_GNUC_UNUSED, GtkMenuClient *pGtkMenuClient)
{
    gboolean bRoot = menuItemIsRoot (pMenuItem);

    if (bRoot)
    {
        return;
    }

    gpointer pMenu = g_object_get_data (G_OBJECT (pMenuItem), "dbusmenugtk-data-gtkmenu");

    if (pMenu == NULL)
    {
        g_warning ("Moving a child when we don't have a submenu!");

        return;
    }

    GtkMenuItem *pChildMenuItem = gtkMenuClientGetMenuItem (pGtkMenuClient, pChild);
    gint nPosition = menuItemGetRealizedPosition (pChild, pMenuItem);
    gtk_menu_reorder_child (GTK_MENU (pMenu), GTK_WIDGET (pChildMenuItem), nPosition);
}

static void gtkMenuClientCreateMenuItem (GtkMenuClient *pClient, MenuItem *pItem, GtkMenuItem *pGtkMenuItem, MenuItem *pParent)
{
    g_object_ref_sink (G_OBJECT (pGtkMenuItem));
    g_object_set_data_full (G_OBJECT (pItem), "dbusmenugtk-data-gtkmenuitem", pGtkMenuItem, (GDestroyNotify) gtkMenuClientDestroyGenericMenuItem);
    g_signal_connect (G_OBJECT (pItem), "property-changed", G_CALLBACK (gtkMenuClientOnMenuItemPropertyChanged), pClient);
    g_signal_connect (G_OBJECT (pItem), "child-removed", G_CALLBACK (gtkMenuClientOnChildRemoved), pClient);
    g_signal_connect (G_OBJECT (pItem), "child-moved", G_CALLBACK (gtkMenuClientOnChildMoved), pClient);
    g_signal_connect (G_OBJECT (pGtkMenuItem), "activate", G_CALLBACK (gtkMenuClientOnMenuItemPressed), pItem);
    GVariant *pVisible = menuItemGetPropertyVariant (pItem, "visible");
    gtkMenuClientSetMenuItemVisibility (pItem, pGtkMenuItem, pVisible);
    GVariant *pEnabled = menuItemGetPropertyVariant (pItem, "enabled");
    gtkMenuClientSetMenuItemSensitivity (pItem, pGtkMenuItem, pEnabled);
    GVariant *pToggleType = menuItemGetPropertyVariant (pItem, "toggle-type");
    gtkMenuClientProcessToggleType (pItem, pGtkMenuItem, pToggleType);
    GVariant *pToggleState = menuItemGetPropertyVariant (pItem, "toggle-state");
    gtkMenuClientProcessToggleState (pItem, pGtkMenuItem, pToggleState);
    GVariant *pChildrenDisplay = menuItemGetPropertyVariant (pItem, "children-display");
    gtkMenuClientProcessSubmenu (pItem, pGtkMenuItem, pChildrenDisplay, pClient);
    GVariant *pDisposition = menuItemGetPropertyVariant (pItem, "disposition");
    gtkMenuClientProcessDisposition (pItem, pGtkMenuItem, pDisposition, pClient);
    GVariant *pDesc = menuItemGetPropertyVariant (pItem, "accessible-desc");
    gtkMenuClientProcessAccessibleDescription (pItem, pGtkMenuItem, pDesc, pClient);
    gtkMenuClientRefreshMenuItemShortcut (pClient, pItem);
    const gchar *sAccessibleDescription = menuItemGetProperty (pItem, "accessible-desc");

    if (sAccessibleDescription != NULL)
    {
        AtkObject *pObject = gtk_widget_get_accessible (GTK_WIDGET (pGtkMenuItem));
        atk_object_set_name (pObject, sAccessibleDescription);
    }

    if (pParent != NULL)
    {
        GList *lChildren = menuItemGetChildren (pParent);
        guint nPosition = 0;

        for (; lChildren != NULL; lChildren = lChildren->next, nPosition++)
        {
            if (lChildren->data == pItem)
            {
                break;
            }
        }

        gtkMenuClientOnChildAdded (pParent, pItem, nPosition, GTK_MENU_CLIENT (pClient));
    }
}

static void gtkMenuClientSetImageUseFallback (GtkWidget *pWidget)
{
    static gboolean bChecked = FALSE;
    static gboolean bAvailable = FALSE;

    if (!bChecked)
    {
        bAvailable = (g_object_class_find_property (G_OBJECT_CLASS (GTK_IMAGE_GET_CLASS (pWidget)), "use-fallback") != NULL);

        if (!bAvailable)
        {
            g_warning ("The 'use-fallback' is not available on GtkImage so icons may not show correctly.");
        }

        bChecked = TRUE;
    }

    if (bAvailable)
    {
        g_object_set (G_OBJECT (pWidget), "use-fallback", TRUE, NULL);
    }
}

static void gtkMenuClientHandleImageProperty (MenuItem *pItem, const gchar *sProperty, GVariant *pVariant, gpointer pUserData)
{
    gint nCompareName = g_strcmp0 (sProperty, "icon-name");
    gint nCompareData = g_strcmp0 (sProperty, "icon-data");

    if (nCompareName != 0 && nCompareData != 0)
    {
        return;
    }

    if (pVariant == NULL)
    {
        gint nCompareName = g_strcmp0 (sProperty, "icon-name");

        if (nCompareName)
        {
            sProperty = "icon-data";
        }
        else
        {
            sProperty = "icon-name";
        }
    }

    GtkMenuItem *pGtkMenuItem = gtkMenuClientGetMenuItem (GTK_MENU_CLIENT (pUserData), pItem);

    if (pGtkMenuItem == NULL)
    {
        g_warning ("Oddly we're handling image properties on a menuitem that doesn't have any GTK structures associated with it.");

        return;
    }

    GtkWidget *pChild = gtk_bin_get_child (GTK_BIN (pGtkMenuItem));
    GtkWidget *pGtkImage = NULL;

    if (pChild != NULL)
    {
        gboolean bImage = GTK_IS_IMAGE (pChild);
        gboolean bBox = GTK_IS_BOX (pChild);

        if (bImage)
        {
            pGtkImage = pChild;
        }
        else if (bBox)
        {
            GList *lChildren = gtk_container_get_children (GTK_CONTAINER (pChild));

            for (GList *lNode = lChildren; lNode != NULL; lNode = lNode->next)
            {
                gboolean bIsImage = GTK_IS_IMAGE (lNode->data);

                if (bIsImage)
                {
                    pGtkImage = GTK_WIDGET (lNode->data);
                }
            }

            g_list_free (lChildren);
        }
    }

    GtkWidget *pExistingImage = pGtkImage;
    nCompareData = g_strcmp0 (sProperty, "icon-data");

    if (!nCompareData && pGtkImage != NULL)
    {
        GtkImageType eType = gtk_image_get_storage_type (GTK_IMAGE (pGtkImage));

        if (eType == GTK_IMAGE_ICON_NAME || eType == GTK_IMAGE_EMPTY)
        {
            const gchar *sIconName = NULL;
            gtk_image_get_icon_name (GTK_IMAGE (pGtkImage), &sIconName, NULL);

            if (sIconName != NULL)
            {
                GtkIconTheme *pTheme = gtk_icon_theme_get_default ();
                gboolean bIcon = gtk_icon_theme_has_icon (pTheme, sIconName);

                if (bIcon)
                {
                    return;
                }
            }
        }
    }

    nCompareName = g_strcmp0 (sProperty, "icon-name");

    if (!nCompareName)
    {
        const gchar *sIconName = menuItemGetProperty (pItem, sProperty);
        gint nCompareBlankIcon = g_strcmp0 (sIconName, "blank-icon");

        if (sIconName == NULL)
        {
            pGtkImage = NULL;
        }
        else if (nCompareBlankIcon == 0)
        {
            pGtkImage = gtk_image_new ();
            gtkMenuClientSetImageUseFallback (pGtkImage);
        }
        else
        {
            GtkTextDirection eDirection = gtk_widget_get_direction (GTK_WIDGET (pGtkMenuItem));
            gchar *sFinalIconName = g_strdup_printf ("%s-%s", sIconName, eDirection == GTK_TEXT_DIR_RTL ? "rtl" : "ltr");
            GtkIconTheme *pTheme = gtk_icon_theme_get_default ();
            gboolean bIcon = gtk_icon_theme_has_icon (pTheme, sFinalIconName);

            if (!bIcon)
            {
                g_free (sFinalIconName);
                sFinalIconName = (gchar*) sIconName;
            }

            if (pGtkImage == NULL)
            {
                pGtkImage = gtk_image_new_from_icon_name (sFinalIconName, GTK_ICON_SIZE_MENU);
                gtkMenuClientSetImageUseFallback (pGtkImage);
            }
            else
            {
                gtk_image_set_from_icon_name (GTK_IMAGE (pGtkImage), sFinalIconName, GTK_ICON_SIZE_MENU);
            }

            if (sFinalIconName != sIconName)
            {
                g_free (sFinalIconName);
            }
        }
    }
    else
    {
        GVariant *pIconVariant = menuItemGetPropertyVariant (pItem, sProperty);
        gsize nIconDataLength = 0;
        const guchar *pIconData = NULL;

        if (pIconVariant != NULL)
        {
            const GVariantType *pType = g_variant_get_type (pIconVariant);
            gboolean bByteArray = g_variant_type_equal (pType, G_VARIANT_TYPE ("ay"));

            if (bByteArray)
            {
                pIconData = g_variant_get_fixed_array (pIconVariant, &nIconDataLength, sizeof (guchar));
            }
        }

        GdkPixbuf *pImage = NULL;

        if (nIconDataLength > 0)
        {
            GInputStream *pInput = g_memory_input_stream_new_from_data (pIconData, nIconDataLength, NULL);

            if (pInput == NULL)
            {
                g_warning ("Could not create input stream from icon property data");
            }
            else
            {
                GError *pError = NULL;
                pImage = gdk_pixbuf_new_from_stream (pInput, NULL, &pError);

                if (pError != NULL)
                {
                    g_warning ("Unable to build Pixbuf from icon data: %s", pError->message);
                    g_error_free (pError);
                }

                g_object_unref (pInput);
            }
        }

        if (pImage == NULL)
        {
            pGtkImage = NULL;
        }
        else
        {
            gint nWidth, nHeight;
            gtk_icon_size_lookup (GTK_ICON_SIZE_MENU, &nWidth, &nHeight);
            gint nPixbufWidth = gdk_pixbuf_get_width (pImage);
            gint nPixbufHeight = gdk_pixbuf_get_height (pImage);

            if (nPixbufWidth > nWidth || nPixbufHeight > nHeight)
            {
                GdkPixbuf *pNewImage = gdk_pixbuf_scale_simple (pImage, nWidth, nHeight, GDK_INTERP_BILINEAR);
                g_object_unref (pImage);
                pImage = pNewImage;
            }

            if (pGtkImage == NULL)
            {
                pGtkImage = gtk_image_new_from_pixbuf (pImage);
            }
            else
            {
                gtk_image_set_from_pixbuf (GTK_IMAGE (pGtkImage), pImage);
            }

            g_clear_object (&pImage);
        }
    }

    if (pGtkImage != NULL)
    {
        gint nWidth, nHeight;
        gtk_icon_size_lookup (GTK_ICON_SIZE_MENU, &nWidth, &nHeight);
        gtk_widget_set_size_request (GTK_WIDGET (pGtkImage), nWidth, nHeight);
        gtk_widget_set_halign (GTK_WIDGET (pGtkImage), GTK_ALIGN_START);
        gtk_widget_set_valign (GTK_WIDGET (pGtkImage), GTK_ALIGN_CENTER);
    }

    GtkWidget *pContainer = pChild;

    if (pContainer != NULL)
    {
        gboolean bIsImage = GTK_IS_IMAGE (pContainer);
        gboolean bIsBox = GTK_IS_BOX (pContainer);

        if (bIsImage)
        {
            pContainer = NULL;
        }
        else if (!bIsBox && pGtkImage != NULL)
        {
            gint nPadding = 0;
            gtk_widget_style_get (GTK_WIDGET (pGtkMenuItem), "toggle-spacing", &nPadding, NULL);
            GtkWidget *pHBox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, nPadding);
            g_object_ref (pContainer);
            gtk_container_remove (GTK_CONTAINER (pGtkMenuItem), pContainer);
            gtk_box_pack_end (GTK_BOX (pHBox), pContainer, TRUE, TRUE, 0);
            gtk_container_add (GTK_CONTAINER (pGtkMenuItem), pHBox);
            gtk_widget_show (pHBox);
            g_object_unref (pContainer);
            pContainer = pHBox;
        }
    }

    if (pGtkImage != pExistingImage)
    {
        if (pExistingImage != NULL)
        {
            gtk_widget_destroy (pExistingImage);
        }

        if (pGtkImage != NULL)
        {
            if (pContainer == NULL)
            {
                gtk_container_add (GTK_CONTAINER (pGtkMenuItem), pGtkImage);
            }
            else
            {
                gtk_box_pack_start (GTK_BOX (pContainer), pGtkImage, FALSE, FALSE, 0);
            }

            gtk_widget_show (pGtkImage);
        }
    }
}

static gboolean gtkMenuClientCreateStandardMenuItem (MenuItem *pNewItem, MenuItem *pParent, MenuClient *pClient, gpointer pUserData G_GNUC_UNUSED)
{
    g_return_val_if_fail (IS_MENU_ITEM (pNewItem), FALSE);
    g_return_val_if_fail (IS_GTK_MENU_CLIENT (pClient), FALSE);
    GtkMenuItem *pGtkMenuItem = GTK_MENU_ITEM (g_object_new (GENERIC_MENU_ITEM_TYPE, NULL));

    if (pGtkMenuItem != NULL)
    {
        const gchar *sLabel = menuItemGetProperty (pNewItem, "label");
        gtk_menu_item_set_label (pGtkMenuItem, sLabel);
        gtkMenuClientCreateMenuItem (GTK_MENU_CLIENT (pClient), pNewItem, pGtkMenuItem, pParent);
    }
    else
    {
        return FALSE;
    }

    GVariant *pIconName = menuItemGetPropertyVariant (pNewItem, "icon-name");
    gtkMenuClientHandleImageProperty (pNewItem, "icon-name", pIconName, pClient);
    GVariant *pIconData = menuItemGetPropertyVariant (pNewItem, "icon-name");
    gtkMenuClientHandleImageProperty (pNewItem, "icon-data", pIconData, pClient);
    g_signal_connect (G_OBJECT (pNewItem), "property-changed", G_CALLBACK (gtkMenuClientHandleImageProperty), pClient);

    return TRUE;
}

static gboolean gtkMenuClientCreateSeparatorMenuItem (MenuItem *pNewItem, MenuItem *pParent, MenuClient *pClient, gpointer pUserData G_GNUC_UNUSED)
{
    g_return_val_if_fail (IS_MENU_ITEM (pNewItem), FALSE);
    g_return_val_if_fail (IS_GTK_MENU_CLIENT (pClient), FALSE);
    GtkMenuItem *pGtkMenuItem = GTK_MENU_ITEM (gtk_separator_menu_item_new ());

    if (pGtkMenuItem != NULL)
    {
        gtkMenuClientCreateMenuItem (GTK_MENU_CLIENT (pClient), pNewItem, pGtkMenuItem, pParent);
    }
    else
    {
        return FALSE;
    }

    return TRUE;
}

static void gtk_menu_client_init (GtkMenuClient *self)
{
    self->pPrivate = gtk_menu_client_get_instance_private (self);
    self->pPrivate->pAccelGroup = NULL;
    self->pPrivate->lOldThemeDirectories = NULL;

    if (m_dThemeDirectories == NULL)
    {
        m_dThemeDirectories = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, NULL);

        g_hash_table_ref (m_dThemeDirectories);
    }
    else
    {
        g_hash_table_ref (m_dThemeDirectories);
    }

    menuClientAddTypeHandler (MENU_CLIENT (self), "standard", gtkMenuClientCreateStandardMenuItem);
    menuClientAddTypeHandler (MENU_CLIENT (self), "separator", gtkMenuClientCreateSeparatorMenuItem);
    g_signal_connect (G_OBJECT (self), "new-menuitem", G_CALLBACK (gtkMenuClientOnNewMenuItem), NULL);
    g_signal_connect (G_OBJECT (self), "item-activate", G_CALLBACK (gtkMenuClientOnItemActivate), NULL);
    g_signal_connect (G_OBJECT (self), "icon-theme-dirs-changed", G_CALLBACK (gtkMenuClientOnThemeDirectoriesChanged), NULL);
    g_signal_connect (G_OBJECT (self), "event-result", G_CALLBACK (gtkMenuClientOnEventResult), NULL);
    gtkMenuClientOnThemeDirectoriesChanged (MENU_CLIENT (self), MENU_CLIENT (self)->pPrivate->lIconDirectories, NULL);
}

static void dbusmenuGtkMenuOnMenuItemRealized (MenuItem *pChild, gpointer pUserData)
{
    g_return_if_fail (IS_DBUSMENU_GTK_MENU (pUserData));
    DbusmenuGtkMenu *pMenu = DBUSMENU_GTK_MENU (pUserData);
    GtkWidget *pChildWidget = GTK_WIDGET (gtkMenuClientGetMenuItem (pMenu->pPrivate->pClient, pChild));

    if (pChildWidget != NULL)
    {
        gtk_menu_shell_append (GTK_MENU_SHELL (pMenu), pChildWidget);
        guint nPosition = menuItemGetRealizedPosition (pChild, menuClientGetRoot (MENU_CLIENT (pMenu->pPrivate->pClient)));
        gtk_menu_reorder_child (GTK_MENU (pMenu), pChildWidget, nPosition);
    }
    else
    {
        g_warning ("Child is realized, but doesn't have a GTK Widget!");
    }
}

static void dbusmenuGtkMenuOnRootChildAdded (MenuItem *pRoot, MenuItem *pChild, guint nPosition G_GNUC_UNUSED, DbusmenuGtkMenu *pMenu)
{
    m_nDbusmenuGtkMenuOnMenuItemRealizedHandler1 = g_signal_connect (G_OBJECT (pChild), "realized", G_CALLBACK (dbusmenuGtkMenuOnMenuItemRealized), pMenu);
    GtkMenuItem *pMenuItem = gtkMenuClientGetMenuItem (pMenu->pPrivate->pClient, pChild);

    if (pMenuItem != NULL)
    {
        GtkWidget *pItem = GTK_WIDGET (pMenuItem);
        gtk_menu_shell_insert (GTK_MENU_SHELL (pMenu), pItem, menuItemGetRealizedPosition (pChild, pRoot));
    }
}

static void dbusmenuGtkMenuOnRootChildMoved (MenuItem *pRoot, MenuItem *pChild, guint nNewPosition G_GNUC_UNUSED, guint nOldPosition G_GNUC_UNUSED, DbusmenuGtkMenu *pMenu)
{
    gtk_menu_reorder_child (GTK_MENU (pMenu), GTK_WIDGET (gtkMenuClientGetMenuItem (pMenu->pPrivate->pClient, pChild)), menuItemGetRealizedPosition (pChild, pRoot));
}

static void dbusmenuGtkMenuRemoveMenuItemSignals (gpointer pData, gpointer pUserData G_GNUC_UNUSED)
{
    if (m_nDbusmenuGtkMenuOnMenuItemRealizedHandler1)
    {
        g_signal_handler_disconnect (G_OBJECT (pData), m_nDbusmenuGtkMenuOnMenuItemRealizedHandler1);
        m_nDbusmenuGtkMenuOnMenuItemRealizedHandler1 = 0;
    }

    if (m_nDbusmenuGtkMenuOnMenuItemRealizedHandler2)
    {
        g_signal_handler_disconnect (G_OBJECT (pData), m_nDbusmenuGtkMenuOnMenuItemRealizedHandler2);
        m_nDbusmenuGtkMenuOnMenuItemRealizedHandler2 = 0;
    }
}

static void dbusmenuGtkMenuOnRootChildRemoved (MenuItem *pRoot, MenuItem *pChild, DbusmenuGtkMenu *pMenu)
{
    dbusmenuGtkMenuRemoveMenuItemSignals (pChild, pMenu);
    GtkWidget *pItem = GTK_WIDGET (gtkMenuClientGetMenuItem (pMenu->pPrivate->pClient, pChild));

    if (pItem != NULL)
    {
        gtk_container_remove (GTK_CONTAINER (pMenu), pItem);
    }

    if (g_list_length (menuItemGetChildren (pRoot)) == 0)
    {
        gtk_widget_hide (GTK_WIDGET (pMenu));
    }
}

static void dbusmenuGtkMenuPopdownAllSubmenus (MenuItem *pMenuItem, gpointer pUserData)
{
    GtkMenu *pMenu = gtkMenuClientGetSubmenu (GTK_MENU_CLIENT (pUserData), pMenuItem);

    if (pMenu != NULL)
    {
        gtk_menu_popdown (pMenu);
    }
}

static void dbusmenuGtkMenuOnRootChanged (GtkMenuClient *pClient, MenuItem *pNewRoot, DbusmenuGtkMenu *pMenu)
{
    if (pMenu->pPrivate->pRoot != NULL)
    {
        GList *lChildren = menuItemGetChildren (pMenu->pPrivate->pRoot);
        g_list_foreach (lChildren, dbusmenuGtkMenuRemoveMenuItemSignals, pMenu);

        if (m_nDbusmenuGtkMenuOnRootChildAddedHandler)
        {
            g_signal_handler_disconnect (G_OBJECT (pMenu->pPrivate->pRoot), m_nDbusmenuGtkMenuOnRootChildAddedHandler);
            m_nDbusmenuGtkMenuOnRootChildAddedHandler = 0;
        }

        if (m_nDbusmenuGtkMenuOnRootChildMovedHandler)
        {
            g_signal_handler_disconnect (G_OBJECT (pMenu->pPrivate->pRoot), m_nDbusmenuGtkMenuOnRootChildMovedHandler);
            m_nDbusmenuGtkMenuOnRootChildMovedHandler = 0;
        }

        if (m_nDbusmenuGtkMenuOnRootChildRemovedHandler)
        {
            g_signal_handler_disconnect (G_OBJECT (pMenu->pPrivate->pRoot), m_nDbusmenuGtkMenuOnRootChildRemovedHandler);
            m_nDbusmenuGtkMenuOnRootChildRemovedHandler = 0;
        }

        menuItemForeach (pMenu->pPrivate->pRoot, dbusmenuGtkMenuPopdownAllSubmenus, pClient);
        g_object_unref (pMenu->pPrivate->pRoot);
        pMenu->pPrivate->pRoot = NULL;
    }

    if (pNewRoot == NULL)
    {
        gtk_widget_hide (GTK_WIDGET (pMenu));

        return;
    }

    pMenu->pPrivate->pRoot = pNewRoot;
    g_object_ref (pMenu->pPrivate->pRoot);
    m_nDbusmenuGtkMenuOnRootChildAddedHandler = g_signal_connect (G_OBJECT (pNewRoot), "child-added", G_CALLBACK (dbusmenuGtkMenuOnRootChildAdded), pMenu);
    m_nDbusmenuGtkMenuOnRootChildMovedHandler = g_signal_connect (G_OBJECT (pNewRoot), "child-moved", G_CALLBACK (dbusmenuGtkMenuOnRootChildMoved), pMenu);
    m_nDbusmenuGtkMenuOnRootChildRemovedHandler = g_signal_connect (G_OBJECT (pNewRoot), "child-removed", G_CALLBACK (dbusmenuGtkMenuOnRootChildRemoved), pMenu);
    guint nCount = 0;

    for (GList *lChild = menuItemGetChildren (pNewRoot); lChild != NULL; lChild = g_list_next (lChild))
    {
        m_nDbusmenuGtkMenuOnMenuItemRealizedHandler2 = g_signal_connect (G_OBJECT (lChild->data), "realized", G_CALLBACK (dbusmenuGtkMenuOnMenuItemRealized), pMenu);
        nCount++;
    }

    if (nCount > 0)
    {
        gtk_widget_show (GTK_WIDGET (pMenu));
    }
    else
    {
        gtk_widget_hide (GTK_WIDGET (pMenu));
    }
}

static void dbusmenuGtkMenuDispose (GObject *pObject)
{
    DbusmenuGtkMenuPrivate *pPrivate = DBUSMENU_GTK_MENU (pObject)->pPrivate;

    if (pPrivate->pRoot != NULL)
    {
        dbusmenuGtkMenuOnRootChanged (pPrivate->pClient, NULL, DBUSMENU_GTK_MENU (pObject));
    }

    g_clear_object (&pPrivate->pClient);

    G_OBJECT_CLASS (dbusmenu_gtk_menu_parent_class)->dispose (pObject);
}

static void dbusmenuGtkMenuFinalize (GObject *pObject)
{
    DbusmenuGtkMenuPrivate *pPrivate = DBUSMENU_GTK_MENU (pObject)->pPrivate;
    g_free (pPrivate->sDbusObject);
    pPrivate->sDbusObject = NULL;
    g_free (pPrivate->sDbusName);
    pPrivate->sDbusName = NULL;
    G_OBJECT_CLASS (dbusmenu_gtk_menu_parent_class)->finalize (pObject);
}

static void dbusmenuGtkMenuBuildClient (DbusmenuGtkMenu *self)
{
    DbusmenuGtkMenuPrivate *pPrivate = self->pPrivate;

    if (pPrivate->pClient == NULL)
    {
        pPrivate->pClient = GTK_MENU_CLIENT (g_object_new (GTK_MENU_CLIENT_TYPE, "dbus-object", pPrivate->sDbusObject, "dbus-name", pPrivate->sDbusName, NULL));
        g_signal_connect (G_OBJECT (pPrivate->pClient), "root-changed", G_CALLBACK (dbusmenuGtkMenuOnRootChanged), self);
    }
}

static void dbusmenuGtkMenuSetProperty (GObject *pObject, guint nId, const GValue *pValue, GParamSpec *pSpec G_GNUC_UNUSED)
{
    DbusmenuGtkMenuPrivate *pPrivate = DBUSMENU_GTK_MENU (pObject)->pPrivate;

    switch (nId)
    {
        case GTK_MENU_PROPERTY_DBUS_NAME:
        {
            pPrivate->sDbusName = g_value_dup_string (pValue);

            if (pPrivate->sDbusName != NULL && pPrivate->sDbusObject != NULL)
            {
                dbusmenuGtkMenuBuildClient (DBUSMENU_GTK_MENU (pObject));
            }

            break;
        }
        case GTK_MENU_PROPERTY_DBUS_OBJECT:
        {
            pPrivate->sDbusObject = g_value_dup_string (pValue);

            if (pPrivate->sDbusName != NULL && pPrivate->sDbusObject != NULL)
            {
                dbusmenuGtkMenuBuildClient (DBUSMENU_GTK_MENU (pObject));
            }

            break;
        }
        default:
        {
            g_warning ("Unknown property %d.", nId);

            return;
        }
    }
}

static void dbusmenuGtkMenuGetProperty (GObject *pObject, guint nId, GValue *pValue, GParamSpec *pSpec G_GNUC_UNUSED)
{
    DbusmenuGtkMenuPrivate *pPrivate = DBUSMENU_GTK_MENU (pObject)->pPrivate;

    switch (nId)
    {
        case GTK_MENU_PROPERTY_DBUS_NAME:
        {
            g_value_set_string (pValue, pPrivate->sDbusName);

            break;
        }
        case GTK_MENU_PROPERTY_DBUS_OBJECT:
        {
            g_value_set_string (pValue, pPrivate->sDbusObject);

            break;
        }
        default:
        {
            g_warning ("Unknown property %d.", nId);

            return;
        }
    }
}

static void dbusmenu_gtk_menu_class_init (DbusmenuGtkMenuClass *pClass)
{
    GObjectClass *pObjectClass = G_OBJECT_CLASS (pClass);
    pObjectClass->dispose = dbusmenuGtkMenuDispose;
    pObjectClass->finalize = dbusmenuGtkMenuFinalize;
    pObjectClass->set_property = dbusmenuGtkMenuSetProperty;
    pObjectClass->get_property = dbusmenuGtkMenuGetProperty;
    GParamSpec *pObject = g_param_spec_string ("dbus-object", "DBus Object we represent", "The Object on the client that we're getting our data from.", NULL, G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);
    g_object_class_install_property (pObjectClass, GTK_MENU_PROPERTY_DBUS_OBJECT, pObject);
    GParamSpec *pName = g_param_spec_string ("dbus-name", "DBus Client we connect to", "Name of the DBus client we're connecting to.", NULL, G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);
    g_object_class_install_property (pObjectClass, GTK_MENU_PROPERTY_DBUS_NAME, pName);
}

static void dbusmenuGtkMenuOnFocus (DbusmenuGtkMenu *pMenu, gpointer pUserData G_GNUC_UNUSED)
{
    DbusmenuGtkMenuPrivate *pPrivate = pMenu->pPrivate;

    if (pPrivate->pClient != NULL)
    {
        menuItemSendAboutToShow (pPrivate->pRoot, NULL, NULL);
    }
}

static void dbusmenu_gtk_menu_init (DbusmenuGtkMenu *self)
{
    self->pPrivate = dbusmenu_gtk_menu_get_instance_private (self);
    self->pPrivate->pClient = NULL;
    self->pPrivate->sDbusObject = NULL;
    self->pPrivate->sDbusName = NULL;
    g_signal_connect (G_OBJECT (self), "focus", G_CALLBACK (dbusmenuGtkMenuOnFocus), self);
}

DbusmenuGtkMenu* dbusmenu_gtkmenu_new (gchar *sDbusName, gchar *sDbusObject)
{
    DbusmenuGtkMenu *pMenu = g_object_new (DBUSMENU_GTK_MENU_TYPE, "dbus-object", sDbusObject, "dbus-name", sDbusName, NULL);

    return pMenu;
}
