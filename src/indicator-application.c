#include <gio/gio.h>
#include <libayatana-indicator/indicator.h>
#include <libayatana-indicator/indicator-object.h>
#include <libayatana-indicator/indicator-image-helper.h>
#include <libayatana-ido/ayatanamenuitemfactory.h>
#include "dbus-shared.h"
#include "dbusmenu.h"

#define INDICATOR_APPLICATION_TYPE (indicatorApplication_get_type ())
#define INDICATOR_APPLICATION(pObject) (G_TYPE_CHECK_INSTANCE_CAST ((pObject), INDICATOR_APPLICATION_TYPE, IndicatorApplication))
#define IS_INDICATOR_APPLICATION(pObject) (G_TYPE_CHECK_INSTANCE_TYPE ((pObject), INDICATOR_APPLICATION_TYPE))

typedef struct
{
    GCancellable *pServiceProxyCancel;
    GDBusProxy *pServiceProxy;
    GList *lApplications;
    GHashTable *dThemeDirs;
    guint nDisconnectKill;
    GCancellable *pGetAppsCancel;
    guint nWatch;
    GDBusConnection *pConnection;
} IndicatorApplicationPrivate;

typedef struct
{
    IndicatorObjectClass parent_class;
} IndicatorApplicationClass;

typedef struct
{
    IndicatorObject parent;
    IndicatorApplicationPrivate *pPrivate;
} IndicatorApplication;

GType indicatorApplication_get_type (void);
INDICATOR_SET_VERSION
INDICATOR_SET_TYPE (INDICATOR_APPLICATION_TYPE)
G_DEFINE_TYPE_WITH_PRIVATE (IndicatorApplication, indicatorApplication, INDICATOR_OBJECT_TYPE)

typedef struct {
    IndicatorObjectEntry cEntry;
    gchar *sIconThemePath;
    gboolean bOldService;
    gchar *sDbusObject;
    gchar *sDbusAddress;
    gchar *sGuide;
    gchar *sLongName;
    gint nPosition;
    GMenuModel *pModel;
    GActionGroup *pActions;
    gboolean bMenuShown;
    gchar *sTooltipIcon;
    gchar *sTooltipMarkup;
} ApplicationEntry;

static void iconThemeRemoveDirFromSearchPath (const char *sDir)
{
    GtkIconTheme *pIconTheme = gtk_icon_theme_get_default ();
    gchar **lPaths = NULL;
    gint nPathCount = 0;
    gtk_icon_theme_get_search_path (pIconTheme, &lPaths, &nPathCount);
    gboolean bFound = FALSE;

    for (gint nPath = 0; nPath < nPathCount; nPath++)
    {
        if (bFound)
        {
            lPaths[nPath - 1] = lPaths[nPath];
        }
        else
        {
            int nComparison = g_strcmp0 (lPaths[nPath], sDir);

            if (!nComparison)
            {
                bFound = TRUE;
                g_free (lPaths[nPath]);
            }
        }
    }

    if (bFound)
    {
        lPaths[nPathCount - 1] = NULL;
        gtk_icon_theme_set_search_path (pIconTheme, (const gchar **)lPaths, nPathCount - 1);
    }

    g_strfreev (lPaths);

    return;
}

static void themeDirUnref (IndicatorApplication *self, const gchar *sDir)
{
    gboolean bContains = g_hash_table_contains (self->pPrivate->dThemeDirs, sDir);

    if (!bContains)
    {
        g_warning("Unref'd a directory '%s' that wasn't in the theme dir hash table.", sDir);
    }
    else
    {
        gpointer pData = g_hash_table_lookup (self->pPrivate->dThemeDirs, sDir);
        int nCount = GPOINTER_TO_INT (pData);

        if (nCount > 1)
        {
            nCount--;
            gchar *sDupDir = g_strdup (sDir);
            g_hash_table_insert (self->pPrivate->dThemeDirs, sDupDir, GINT_TO_POINTER (nCount));
        }
        else
        {
            iconThemeRemoveDirFromSearchPath (sDir);
            g_hash_table_remove (self->pPrivate->dThemeDirs, sDir);
        }
    }
}

static void onApplicationRemoved (IndicatorApplication *self, gint nPosition)
{
    g_return_if_fail (IS_INDICATOR_APPLICATION (self));
    ApplicationEntry *pApp = (ApplicationEntry*) g_list_nth_data (self->pPrivate->lApplications, nPosition);

    if (pApp == NULL)
    {
        g_warning ("Unable to find application at position: %d", nPosition);

        return;
    }

    self->pPrivate->lApplications = g_list_remove (self->pPrivate->lApplications, pApp);
    g_signal_emit (G_OBJECT (self), INDICATOR_OBJECT_SIGNAL_ENTRY_REMOVED_ID, 0, &(pApp->cEntry), TRUE);

    if (pApp->sIconThemePath != NULL)
    {
        themeDirUnref (self, pApp->sIconThemePath);
        g_free (pApp->sIconThemePath);
    }

    if (pApp->sDbusAddress != NULL)
    {
        g_free (pApp->sDbusAddress);
    }

    if (pApp->sDbusObject != NULL)
    {
        g_free (pApp->sDbusObject);
    }

    if (pApp->sGuide != NULL)
    {
        g_free (pApp->sGuide);
    }

    if (pApp->sLongName != NULL)
    {
        g_free (pApp->sLongName);
    }

    g_clear_object (&pApp->cEntry.image);
    g_clear_object (&pApp->cEntry.label);
    g_clear_object (&pApp->cEntry.menu);

    if (pApp->cEntry.accessible_desc != NULL)
    {
        g_free ((gchar*) pApp->cEntry.accessible_desc);
    }

    if (pApp->cEntry.name_hint != NULL)
    {
        g_free ((gchar*) pApp->cEntry.name_hint);
    }

    g_free (pApp->sTooltipIcon);
    g_free (pApp->sTooltipMarkup);
    g_clear_object (&pApp->pModel);
    g_clear_object (&pApp->pActions);
    g_free (pApp);

    return;
}

static void indicatorApplicationDispose (GObject *pObject)
{
    IndicatorApplication *self = INDICATOR_APPLICATION (pObject);

    if (self->pPrivate->nDisconnectKill != 0)
    {
        g_source_remove (self->pPrivate->nDisconnectKill);
    }

    if (self->pPrivate->pGetAppsCancel != NULL)
    {
        g_cancellable_cancel (self->pPrivate->pGetAppsCancel);
        g_clear_object (&self->pPrivate->pGetAppsCancel);
    }

    while (self->pPrivate->lApplications != NULL)
    {
        onApplicationRemoved (INDICATOR_APPLICATION (pObject), 0);
    }

    g_clear_object (&self->pPrivate->pServiceProxy);

    if (self->pPrivate->pServiceProxyCancel != NULL)
    {
        g_cancellable_cancel (self->pPrivate->pServiceProxyCancel);
        g_clear_object (&self->pPrivate->pServiceProxyCancel);
    }

    if (self->pPrivate->dThemeDirs != NULL)
    {
        GHashTableIter pIter;
        g_hash_table_iter_init (&pIter, self->pPrivate->dThemeDirs);
        gpointer pDirectory = NULL;

        while (g_hash_table_iter_next (&pIter, &pDirectory, NULL))
        {
            iconThemeRemoveDirFromSearchPath (pDirectory);
        }

        g_hash_table_destroy (self->pPrivate->dThemeDirs);
        self->pPrivate->dThemeDirs = NULL;
    }

    if (self->pPrivate->nWatch != 0)
    {
        g_bus_unwatch_name (self->pPrivate->nWatch);
        self->pPrivate->nWatch = 0;
    }

    g_clear_object (&self->pPrivate->pConnection);
    G_OBJECT_CLASS (indicatorApplication_parent_class)->dispose (pObject);

    return;
}

static GList* getEntries (IndicatorObject *pObject)
{
    g_return_val_if_fail (IS_INDICATOR_APPLICATION (pObject), NULL);
    IndicatorApplication *self = INDICATOR_APPLICATION (pObject);

    GList *lRetval = NULL;

    for (GList *lAppPointer = self->pPrivate->lApplications; lAppPointer != NULL; lAppPointer = g_list_next (lAppPointer))
    {
        IndicatorObjectEntry *pEntry = &(((ApplicationEntry*) lAppPointer->data)->cEntry);
        lRetval = g_list_prepend (lRetval, pEntry);
    }

    if (lRetval != NULL)
    {
        lRetval = g_list_reverse (lRetval);
    }

    return lRetval;
}

static guint getLocation (IndicatorObject *pObject, IndicatorObjectEntry *pEntry)
{
    g_return_val_if_fail (IS_INDICATOR_APPLICATION (pObject), 0);
    IndicatorApplication *self = INDICATOR_APPLICATION (pObject);
    gint nIndex = g_list_index (self->pPrivate->lApplications, pEntry);

    return nIndex;
}

static void indicatorApplicationFinalize (GObject *pObject)
{
    G_OBJECT_CLASS (indicatorApplication_parent_class)->finalize (pObject);

    return;
}

static void entrySecondaryActivate (IndicatorObject *pObject, IndicatorObjectEntry *pEntry, guint nTime, gpointer pData G_GNUC_UNUSED)
{
    g_return_if_fail (IS_INDICATOR_APPLICATION (pObject));
    IndicatorApplication *self = INDICATOR_APPLICATION (pObject);
    g_return_if_fail (self->pPrivate->pServiceProxy);
    GList *lItem = g_list_find (self->pPrivate->lApplications, pEntry);

    if (lItem == NULL)
    {
        return;
    }

    ApplicationEntry *pApp = lItem->data;

    if (pApp && pApp->sDbusAddress && pApp->sDbusObject && self->pPrivate->pServiceProxy)
    {
        g_dbus_proxy_call (self->pPrivate->pServiceProxy, "ApplicationSecondaryActivateEvent", g_variant_new ("(ssu)", pApp->sDbusAddress, pApp->sDbusObject, nTime), G_DBUS_CALL_FLAGS_NONE, -1, NULL, NULL, NULL);
    }
}

static void entryScrolled (IndicatorObject *pObject, IndicatorObjectEntry *pEntry, gint nDelta, IndicatorScrollDirection nDirection)
{
    g_return_if_fail (IS_INDICATOR_APPLICATION (pObject));
    IndicatorApplication *self = INDICATOR_APPLICATION (pObject);
    g_return_if_fail (self->pPrivate->pServiceProxy);
    GList *lItem = g_list_find (self->pPrivate->lApplications, pEntry);

    if (lItem == NULL)
    {
        return;
    }

    ApplicationEntry *pApp = lItem->data;

    if (pApp && pApp->sDbusAddress && pApp->sDbusObject && self->pPrivate->pServiceProxy)
    {
        g_dbus_proxy_call (self->pPrivate->pServiceProxy, "ApplicationScrollEvent", g_variant_new ("(ssiu)", pApp->sDbusAddress, pApp->sDbusObject, nDelta, nDirection), G_DBUS_CALL_FLAGS_NONE, -1, NULL, NULL, NULL);
    }
}

static void indicatorApplication_class_init (IndicatorApplicationClass *pClass)
{
    GObjectClass *pObjectClass = G_OBJECT_CLASS (pClass);
    pObjectClass->dispose = indicatorApplicationDispose;
    pObjectClass->finalize = indicatorApplicationFinalize;
    IndicatorObjectClass *pIndicatorObjectClass = INDICATOR_OBJECT_CLASS (pClass);
    pIndicatorObjectClass->get_entries = getEntries;
    pIndicatorObjectClass->get_location = getLocation;
    pIndicatorObjectClass->secondary_activate = entrySecondaryActivate;
    pIndicatorObjectClass->entry_scrolled = entryScrolled;

    return;
}

static void themeDirRef (IndicatorApplication *self, const gchar *sDir)
{
    int nCount = GPOINTER_TO_INT (g_hash_table_lookup (self->pPrivate->dThemeDirs, sDir));

    if (nCount != 0)
    {
        nCount++;
    }
    else
    {
        GtkIconTheme *pTheme = gtk_icon_theme_get_default ();
        gtk_icon_theme_append_search_path (pTheme, sDir);
        g_debug ("\tAppending search path: %s", sDir);
        nCount = 1;
    }

    gchar *sDupDir = g_strdup (sDir);
    g_hash_table_insert (self->pPrivate->dThemeDirs, sDupDir, GINT_TO_POINTER (nCount));

    return;
}

static gint measureString (GtkStyleContext *pContext, PangoContext *pPangoContext, const gchar *sString)
{
    PangoLayout *pLayout = pango_layout_new (pPangoContext);
    pango_layout_set_text (pLayout, sString, -1);
    PangoFontDescription *pDescription = NULL;
    GtkStateFlags nFlags = gtk_style_context_get_state (pContext);
    gtk_style_context_get (pContext, nFlags, GTK_STYLE_PROPERTY_FONT, &pDescription, NULL);

    if (pDescription)
    {
        pango_layout_set_font_description (pLayout, pDescription);
        pango_font_description_free (pDescription);
    }

    gint width = 0;
    pango_layout_get_pixel_size(pLayout, &width, NULL);
    g_object_unref (pLayout);

    return width;
}

static void guessLabelSize (ApplicationEntry *pApp)
{
    if (pApp->cEntry.label == NULL)
    {
        return;
    }

    GtkStyleContext *pContext = gtk_widget_get_style_context (GTK_WIDGET (pApp->cEntry.label));
    PangoContext *pPangoContext = gtk_widget_get_pango_context (GTK_WIDGET (pApp->cEntry.label));
    const gchar *sText = gtk_label_get_text (pApp->cEntry.label);
    gint nLength = measureString (pContext, pPangoContext, sText);

    if (pApp->sGuide != NULL)
    {
        gint nGuideLen = measureString (pContext, pPangoContext, pApp->sGuide);

        if (nGuideLen > nLength)
        {
            nLength = nGuideLen;
        }
    }

    gtk_widget_set_size_request (GTK_WIDGET (pApp->cEntry.label), nLength, -1);

    return;
}

static void setTooltip (ApplicationEntry *pEntry, const gchar *sTooltipIcon, const gchar *sTooltipTitle, const gchar *sTooltipDescription)
{
    g_free (pEntry->sTooltipIcon);
    pEntry->sTooltipIcon = NULL;
    g_free (pEntry->sTooltipMarkup);
    pEntry->sTooltipMarkup = NULL;

    if (sTooltipTitle && sTooltipTitle[0] != '\0' && sTooltipDescription && sTooltipDescription[0] != '\0')
    {
        pEntry->sTooltipMarkup = g_strdup_printf ("<b>%s</b>\n\n%s", sTooltipTitle, sTooltipDescription);
    }
    else if (sTooltipTitle && sTooltipTitle[0] != '\0')
    {
        pEntry->sTooltipMarkup = g_strdup (sTooltipTitle);
    }
    else if (sTooltipDescription && sTooltipDescription[0] != '\0')
    {
        pEntry->sTooltipMarkup = g_strdup (sTooltipDescription);
    }

    if (sTooltipIcon && sTooltipIcon[0] != '\0')
    {
        pEntry->sTooltipIcon = g_strdup (sTooltipIcon);
    }
}

static void onMenuPoppedUp (GtkWidget *pWidget G_GNUC_UNUSED, gpointer pFlippedRect G_GNUC_UNUSED, gpointer pFinalRect G_GNUC_UNUSED, gboolean bFlippedX G_GNUC_UNUSED, gboolean bFlippedY G_GNUC_UNUSED, gpointer pData)
{
    ApplicationEntry *pEntry = (ApplicationEntry*) pData;
    pEntry->bMenuShown = TRUE;
}

static void onMenuHide (GtkWidget *pWidget G_GNUC_UNUSED, gpointer pData)
{
    ApplicationEntry *pEntry = (ApplicationEntry*) pData;
    pEntry->bMenuShown = FALSE;
}

static gboolean onQueryTooltip (GtkWidget *pWidget G_GNUC_UNUSED, gint nX G_GNUC_UNUSED, gint nY G_GNUC_UNUSED, gboolean bKeyboardMode G_GNUC_UNUSED, GtkTooltip *pTooltip, gpointer pData)
{
    ApplicationEntry *pEntry = (ApplicationEntry*) pData;

    if (!pEntry->bMenuShown && pEntry->sTooltipMarkup)
    {
        gtk_tooltip_set_markup (pTooltip, pEntry->sTooltipMarkup);

        if (pEntry->sTooltipIcon)
        {
            gtk_tooltip_set_icon_from_icon_name (pTooltip, pEntry->sTooltipIcon, GTK_ICON_SIZE_LARGE_TOOLBAR);
        }

        return TRUE;
    }

    return FALSE;
}

static GtkLabel* findMenuItemLabel (GtkWidget *pWidget)
{
    if (GTK_IS_LABEL (pWidget))
    {
        return GTK_LABEL (pWidget);
    }

    if (GTK_IS_CONTAINER (pWidget))
    {
        GList *lChildren = gtk_container_get_children (GTK_CONTAINER (pWidget));

        for (GList *lChild = lChildren; lChild != NULL; lChild = lChild->next)
        {
            GtkLabel *pLabel = findMenuItemLabel (lChild->data);

            if (pLabel != NULL)
            {
                g_list_free (lChildren);

                return pLabel;
            }
        }

        g_list_free (lChildren);
    }

    return NULL;
}

static void applyMenuChangesInternal (GMenuModel *pModel, GtkMenuShell *pMenuShell, GList **ppChild)
{
    gint nItems = g_menu_model_get_n_items (pModel);

    for (gint nItem = 0; nItem < nItems; ++nItem)
    {
        GMenuModel *pSection = g_menu_model_get_item_link (pModel, nItem, G_MENU_LINK_SECTION);
        GMenuModel *pSubmenu = g_menu_model_get_item_link (pModel, nItem, G_MENU_LINK_SUBMENU);

        // Sections share the parent menu shell and widget cursor.

        if (pSection != NULL)
        {
            applyMenuChangesInternal (pSection, pMenuShell, ppChild);

            g_object_unref (pSection);
        }

        // A section-only item is structural and has no corresponding widget. An item with a submenu, however, has a visible parent menu item.

        if (pSection == NULL || pSubmenu != NULL)
        {
            // Skip separators introduced by sections.

            while (*ppChild != NULL && GTK_IS_SEPARATOR_MENU_ITEM ((*ppChild)->data))
            {
                *ppChild = (*ppChild)->next;
            }

            if (*ppChild == NULL)
            {
                if (pSubmenu != NULL)
                {
                    g_object_unref (pSubmenu);
                }

                continue;
            }

            GtkWidget *pMenuItem = (*ppChild)->data;
            *ppChild = (*ppChild)->next;

            // Apply changes if requested by the model

            GVariant *pUseMarkup = g_menu_model_get_item_attribute_value (pModel, nItem, "use-markup", G_VARIANT_TYPE_STRING);

            if (pUseMarkup != NULL)
            {
                const gchar *sUseMarkup = g_variant_get_string (pUseMarkup, NULL);
                gint nTrueCompare = g_ascii_strcasecmp (sUseMarkup, "TRUE");

                if (nTrueCompare == 0)
                {
                    GtkLabel *pLabel = findMenuItemLabel (pMenuItem);

                    if (pLabel != NULL)
                    {
                        gtk_label_set_use_markup (pLabel, TRUE);
                    }
                }

                g_variant_unref (pUseMarkup);
            }

            GVariant *pIdo = g_menu_model_get_item_attribute_value (pModel, nItem, "x-ayatana-type", G_VARIANT_TYPE_STRING);

            if (pIdo != NULL)
            {
                const gchar *sName = gtk_widget_get_name (pMenuItem);
                const gchar *sIdo = g_variant_get_string (pIdo, NULL);
                gint nNameComp = g_strcmp0 (sName, sIdo);

                if (nNameComp)
                {
                    GList *lChildren = gtk_container_get_children (GTK_CONTAINER (pMenuShell));
                    gint nPosition = g_list_index (lChildren, pMenuItem);
                    g_list_free (lChildren);

                    if (nPosition != -1)
                    {
                        GActionGroup *pActionGroup = gtk_widget_get_action_group (GTK_WIDGET (pMenuShell), "indicator");

                        if (pActionGroup)
                        {
                            GMenuItem *pMenuModelItem = g_menu_item_new_from_model (pModel, nItem);
                            gchar *sAction = NULL;
                            gboolean bResult = g_menu_item_get_attribute (pMenuModelItem, G_MENU_ATTRIBUTE_ACTION, "s", &sAction);

                            if (bResult)
                            {
                                gboolean bPrefix = g_str_has_prefix (sAction, "indicator.");

                                if (bPrefix)
                                {
                                    g_menu_item_set_attribute (pMenuModelItem, G_MENU_ATTRIBUTE_ACTION, "s", sAction + 10);
                                }

                                g_free (sAction);
                            }

                            GtkWidget *pMenuItemNew = NULL;
                            GList *lFactory = ayatana_menu_item_factory_get_all ();

                            for (; lFactory != NULL && pMenuItemNew == NULL; lFactory = lFactory->next)
                            {
                                pMenuItemNew = GTK_WIDGET (ayatana_menu_item_factory_create_menu_item (lFactory->data, sIdo, pMenuModelItem, pActionGroup));

                                if (pMenuItemNew)
                                {
                                    gtk_widget_set_name (GTK_WIDGET (pMenuItemNew), sIdo);
                                    gtk_widget_show (pMenuItemNew);
                                    gtk_container_remove (GTK_CONTAINER (pMenuShell), pMenuItem);
                                    gtk_menu_shell_insert (pMenuShell, pMenuItemNew, nPosition);
                                    pMenuItem = pMenuItemNew;

                                    break;
                                }
                            }

                            g_object_unref (pMenuModelItem);
                        }
                    }
                }

                g_variant_unref (pIdo);
            }

            // Submenus have their own menu shell and widget cursor.

            if (pSubmenu != NULL)
            {
                GtkWidget *pSubmenuWidget = gtk_menu_item_get_submenu (GTK_MENU_ITEM (pMenuItem));

                if (GTK_IS_MENU (pSubmenuWidget))
                {
                    GList *lSubmenuChildren = gtk_container_get_children (GTK_CONTAINER (pSubmenuWidget));
                    GList *pSubmenuChild = lSubmenuChildren;
                    applyMenuChangesInternal (pSubmenu, GTK_MENU_SHELL (pSubmenuWidget), &pSubmenuChild);
                    g_list_free (lSubmenuChildren);
                }

                g_object_unref (pSubmenu);
            }
        }
        else if (pSubmenu != NULL)
        {
            // This branch is intentionally unreachable: a submenu always makes the item visible, even if it also has a section link.

            g_object_unref (pSubmenu);
        }
    }
}

static void applyMenuChanges (GMenuModel *pModel, GtkMenuShell *pMenuShell)
{
    GList *lChildren = gtk_container_get_children (GTK_CONTAINER (pMenuShell));
    GList *pChild = lChildren;
    applyMenuChangesInternal (pModel, pMenuShell, &pChild);
    g_list_free (lChildren);
}

static gboolean onTooltipConnect (gpointer pData)
{
    ApplicationEntry *pEntry = (ApplicationEntry*) pData;

    if (pEntry->cEntry.label)
    {
        gtk_widget_set_has_tooltip (GTK_WIDGET (pEntry->cEntry.label), TRUE);
        g_signal_connect (pEntry->cEntry.label, "query-tooltip", G_CALLBACK (onQueryTooltip), pEntry);
    }

    if (pEntry->cEntry.image)
    {
        gtk_widget_set_has_tooltip (GTK_WIDGET (pEntry->cEntry.image), TRUE);
        g_signal_connect (pEntry->cEntry.image, "query-tooltip", G_CALLBACK (onQueryTooltip), pEntry);
    }

    if (pEntry->pModel)
    {
        applyMenuChanges (pEntry->pModel, GTK_MENU_SHELL (pEntry->cEntry.menu));
    }

    return G_SOURCE_REMOVE;
}

static void applicationAddedFinish (ApplicationEntry *pEntry)
{
    g_object_ref (pEntry->cEntry.image);
    g_object_ref (pEntry->cEntry.menu);
    gtk_widget_set_visible (GTK_WIDGET (pEntry->cEntry.image), pEntry->sLongName != NULL);
    gtk_widget_hide (GTK_WIDGET (pEntry->cEntry.menu));
    IndicatorApplication *self = INDICATOR_APPLICATION (pEntry->cEntry.parent_object);
    self->pPrivate->lApplications = g_list_insert (self->pPrivate->lApplications, pEntry, pEntry->nPosition);
    g_signal_emit (G_OBJECT (pEntry->cEntry.parent_object), INDICATOR_OBJECT_SIGNAL_ENTRY_ADDED_ID, 0, &(pEntry->cEntry), TRUE);
    g_signal_connect (pEntry->cEntry.menu, "popped-up", G_CALLBACK (onMenuPoppedUp), pEntry);
    g_signal_connect (pEntry->cEntry.menu, "hide", G_CALLBACK (onMenuHide), pEntry);

    // Make sure our widgets are constructed and displayed
    g_timeout_add_seconds (2, onTooltipConnect, pEntry);
}

static void onMenuModelChanged (GMenuModel *pModel, gint nPosition G_GNUC_UNUSED, gint nRemoved G_GNUC_UNUSED, gint nAdded G_GNUC_UNUSED, gpointer pData)
{
    ApplicationEntry *pEntry = (ApplicationEntry*) pData;

    if (pEntry->cEntry.menu != NULL)
    {
        applyMenuChanges (pModel, GTK_MENU_SHELL (pEntry->cEntry.menu));
    }
}

static void onMenuModelInit (GMenuModel *pModel, gint nPosition G_GNUC_UNUSED, gint nRemoved G_GNUC_UNUSED, gint nAdded G_GNUC_UNUSED, gpointer pData)
{
    ApplicationEntry *pEntry = (ApplicationEntry*) pData;
    g_signal_handlers_disconnect_by_data (pEntry->pModel, pEntry);
    pEntry->cEntry.menu = GTK_MENU (gtk_menu_new_from_model (G_MENU_MODEL (pModel)));
    IndicatorApplication *self = INDICATOR_APPLICATION (pEntry->cEntry.parent_object);
    pEntry->pActions = G_ACTION_GROUP (g_dbus_action_group_get (self->pPrivate->pConnection, pEntry->sDbusAddress, pEntry->sDbusObject));
    gtk_widget_insert_action_group (GTK_WIDGET (pEntry->cEntry.menu), "indicator", pEntry->pActions);
    applicationAddedFinish (pEntry);

    if (pEntry->pModel)
    {
        g_signal_connect (pEntry->pModel, "items-changed", G_CALLBACK (onMenuModelChanged), pEntry);
    }
}

static void applicationAdded (IndicatorApplication *self, const gchar *sIconName, gint nPosition, const gchar *sDbusAddress, const gchar *sDbusObject, const gchar *sIconThemePath, const gchar *sLabel, const gchar *sGuide, const gchar *sAccessibleDesc, const gchar *sHint, const gchar *sTooltipIcon, const gchar *sTooltipTitle, const gchar *sTooltipDescription)
{
    g_return_if_fail (IS_INDICATOR_APPLICATION (self));
    g_debug ("Building new application entry: %s  with icon: %s at position %i", sDbusAddress, sIconName, nPosition);
    ApplicationEntry *pApp = g_new0 (ApplicationEntry, 1);
    pApp->bMenuShown = FALSE;
    pApp->cEntry.parent_object = INDICATOR_OBJECT (self);
    pApp->nPosition = nPosition;
    pApp->bOldService = FALSE;
    pApp->sIconThemePath = NULL;

    if (sIconThemePath != NULL && sIconThemePath[0] != '\0')
    {
        pApp->sIconThemePath = g_strdup (sIconThemePath);
        themeDirRef (self, sIconThemePath);
    }

    pApp->sDbusAddress = g_strdup (sDbusAddress);
    pApp->sDbusObject = g_strdup (sDbusObject);
    pApp->sGuide = NULL;
    pApp->sLongName = NULL;

    if (sIconName != NULL && sIconName[0] != '\0')
    {
        gboolean bSuffix = g_str_has_suffix (sIconName, "panel");

        if (!bSuffix)
        {
            pApp->sLongName = g_strdup_printf ("%s-panel", sIconName);
        }
        else
        {
            pApp->sLongName = g_strdup (sIconName);
        }
    }

    pApp->cEntry.image = indicator_image_helper (pApp->sLongName);

    if (sLabel == NULL || sLabel[0] == '\0')
    {
        pApp->cEntry.label = NULL;
    }
    else
    {
        pApp->cEntry.label = GTK_LABEL (gtk_label_new (sLabel));
        g_object_ref (G_OBJECT (pApp->cEntry.label));
        gtk_widget_show (GTK_WIDGET (pApp->cEntry.label));

        if (pApp->sGuide != NULL)
        {
            g_free (pApp->sGuide);
            pApp->sGuide = NULL;
        }

        if (sGuide != NULL)
        {
            pApp->sGuide = g_strdup (sGuide);
        }

        guessLabelSize (pApp);
    }

    if (sAccessibleDesc == NULL || sAccessibleDesc[0] == '\0')
    {
        pApp->cEntry.accessible_desc = NULL;
    }
    else
    {
        pApp->cEntry.accessible_desc = g_strdup (sAccessibleDesc);
    }

    if (sHint == NULL || sHint[0] == '\0')
    {
        pApp->cEntry.name_hint = NULL;
    }
    else
    {
        pApp->cEntry.name_hint = g_strdup (sHint);
    }

    setTooltip (pApp, sTooltipIcon, sTooltipTitle, sTooltipDescription);
    gboolean bGLibMenu = g_str_has_prefix (sDbusObject, "/org/ayatana/appindicator/");

    if (bGLibMenu)
    {
        pApp->pModel = G_MENU_MODEL (g_dbus_menu_model_get (self->pPrivate->pConnection, sDbusAddress, sDbusObject));

        // Trigger initial population of the lazy GDBusMenuModel.
        g_signal_connect (pApp->pModel, "items-changed", G_CALLBACK (onMenuModelInit), pApp);
        g_menu_model_get_n_items (pApp->pModel);
    }
    else
    {
        pApp->cEntry.menu = GTK_MENU (dbusmenu_gtkmenu_new ((gchar*) sDbusAddress, (gchar*) sDbusObject));
        applicationAddedFinish (pApp);
    }
}

static void getApplications (GObject *pObject G_GNUC_UNUSED, GAsyncResult *pAsyncResult, gpointer pUserData)
{
    IndicatorApplication *self = INDICATOR_APPLICATION (pUserData);
    GError *pError = NULL;
    GVariant *pResult = g_dbus_proxy_call_finish (self->pPrivate->pServiceProxy, pAsyncResult, &pError);

    if (self->pPrivate->pGetAppsCancel != NULL)
    {
        if (pError == NULL || pError->domain != G_IO_ERROR || pError->code != G_IO_ERROR_CANCELLED)
        {
            g_clear_object (&self->pPrivate->pGetAppsCancel);
        }
    }

    if (pError != NULL)
    {
        g_warning ("Unable to get application list: %s", pError->message);
        g_error_free (pError);

        return;
    }

    while (self->pPrivate->lApplications != NULL)
    {
        onApplicationRemoved (self, 0);
    }

    GVariantIter *pIter = NULL;
    g_variant_get (pResult, "(a(sisosssssssss))", &pIter);
    GVariant *pChild = NULL;

    while ((pChild = g_variant_iter_next_value (pIter)))
    {
        gchar *sIconName = NULL;
        gint nPosition = 0;
        gchar *sDbusAddress = NULL;
        gchar *sDbusObject = NULL;
        gchar *sIconThemePath = NULL;
        gchar *sLabel = NULL;
        gchar *sGuide = NULL;
        gchar *sAccessibleDesc = NULL;
        gchar *sHint = NULL;
        gchar *sTitle = NULL;
        gchar *sTooltipIcon = NULL;
        gchar *sTooltipTitle = NULL;
        gchar *sTooltipDescription = NULL;
        g_variant_get (pChild, "(sisosssssssss)", &sIconName, &nPosition, &sDbusAddress, &sDbusObject, &sIconThemePath, &sLabel, &sGuide, &sAccessibleDesc, &sHint, &sTitle, &sTooltipIcon, &sTooltipTitle, &sTooltipDescription);
        applicationAdded (self, sIconName, nPosition, sDbusAddress, sDbusObject, sIconThemePath, sLabel, sGuide, sAccessibleDesc, sHint, sTooltipIcon, sTooltipTitle, sTooltipDescription);
        g_free (sIconName);
        g_free (sDbusAddress);
        g_free (sDbusObject);
        g_free (sIconThemePath);
        g_free (sLabel);
        g_free (sGuide);
        g_free (sAccessibleDesc);
        g_free (sHint);
        g_free (sTitle);
        g_free (sTooltipIcon);
        g_free (sTooltipTitle);
        g_free (sTooltipDescription);
        g_variant_unref (pChild);
    }

    g_variant_iter_free (pIter);
    g_variant_unref (pResult);
}

static void onSignal (GDBusProxy *pProxy G_GNUC_UNUSED, gchar *sSenderName G_GNUC_UNUSED, gchar *sSignalName, GVariant *pParameters, gpointer pUserData)
{
    IndicatorApplication *self = INDICATOR_APPLICATION (pUserData);

    if (self->pPrivate->pGetAppsCancel != NULL)
    {
        g_cancellable_cancel (self->pPrivate->pGetAppsCancel);
        g_object_unref (self->pPrivate->pGetAppsCancel);
        self->pPrivate->pGetAppsCancel = g_cancellable_new ();
        g_dbus_proxy_call (self->pPrivate->pServiceProxy, "GetApplications", NULL, G_DBUS_CALL_FLAGS_NONE, -1, self->pPrivate->pGetAppsCancel, getApplications, self);

        return;
    }

    gint nComparison = g_strcmp0 (sSignalName, "ApplicationAdded");

    if (nComparison == 0)
    {
        gchar *sIconName = NULL;
        gint nPosition = 0;
        gchar *sDbusAddress = NULL;
        gchar *sDbusObject = NULL;
        gchar *sIconThemePath = NULL;
        gchar *sLabel = NULL;
        gchar *sGuide = NULL;
        gchar *sAccessibleDesc = NULL;
        gchar *sHint = NULL;
        gchar *sTitle = NULL;
        gchar *sTooltipIcon = NULL;
        gchar *sTooltipTitle = NULL;
        gchar *sTooltipDescription = NULL;
        g_variant_get (pParameters, "(sisosssssssss)", &sIconName, &nPosition, &sDbusAddress, &sDbusObject, &sIconThemePath, &sLabel, &sGuide, &sAccessibleDesc, &sHint, &sTitle, &sTooltipIcon, &sTooltipTitle, &sTooltipDescription);
        applicationAdded(self, sIconName, nPosition, sDbusAddress, sDbusObject, sIconThemePath, sLabel, sGuide, sAccessibleDesc, sHint, sTooltipIcon, sTooltipTitle, sTooltipDescription);
        g_free (sIconName);
        g_free (sDbusAddress);
        g_free (sDbusObject);
        g_free (sIconThemePath);
        g_free (sLabel);
        g_free (sGuide);
        g_free (sAccessibleDesc);
        g_free (sHint);
        g_free (sTitle);
        g_free (sTooltipIcon);
        g_free (sTooltipTitle);
        g_free (sTooltipDescription);
    }

    nComparison = g_strcmp0 (sSignalName, "ApplicationRemoved");

    if (nComparison == 0)
    {
        gint nPosition = 0;
        g_variant_get (pParameters, "(i)", &nPosition);
        onApplicationRemoved (self, nPosition);
    }

    nComparison = g_strcmp0 (sSignalName, "ApplicationCloseMenu");

    if (nComparison == 0)
    {
        gint nPosition = 0;
        g_variant_get (pParameters, "(i)", &nPosition);
        ApplicationEntry *pApp = (ApplicationEntry*) g_list_nth_data (self->pPrivate->lApplications, nPosition);

        if (pApp == NULL)
        {
            g_warning ("Unable to find application at position: %d", nPosition);

            return;
        }

        if (pApp->cEntry.menu != NULL)
        {
            gtk_menu_popdown (pApp->cEntry.menu);
        }
    }

    nComparison = g_strcmp0 (sSignalName, "ApplicationIconChanged");

    if (nComparison == 0)
    {
        gint nPosition = 0;
        gchar *sIconName = NULL;
        gchar *sIconDesc = NULL;
        g_variant_get (pParameters, "(iss)", &nPosition, &sIconName, &sIconDesc);
        ApplicationEntry *pApp = (ApplicationEntry *) g_list_nth_data (self->pPrivate->lApplications, nPosition);

        if (pApp == NULL)
        {
            g_warning ("Unable to find application at position: %d", nPosition);

            return;
        }

        if (sIconName == NULL)
        {
            g_warning ("We can't have a NULL icon name on %d", nPosition);

            return;
        }

        if (pApp->sLongName != NULL)
        {
            g_free (pApp->sLongName);
            pApp->sLongName = NULL;
        }

        if (sIconName[0] != '\0')
        {
            gboolean bSuffix = g_str_has_suffix (sIconName, "panel");

            if (!bSuffix)
            {
                pApp->sLongName = g_strdup_printf ("%s-panel", sIconName);
            }
            else
            {
                pApp->sLongName = g_strdup (sIconName);
            }
        }

        if (pApp->sLongName != NULL)
        {
            indicator_image_helper_update (pApp->cEntry.image, pApp->sLongName);
        }

        gtk_widget_set_visible (GTK_WIDGET (pApp->cEntry.image), pApp->sLongName != NULL);
        nComparison = g_strcmp0 (pApp->cEntry.accessible_desc, sIconDesc);

        if (nComparison != 0)
        {
            if (pApp->cEntry.accessible_desc != NULL)
            {
                g_free ((gchar*) pApp->cEntry.accessible_desc);
                pApp->cEntry.accessible_desc = NULL;
            }

            if (sIconDesc != NULL && sIconDesc[0] != '\0')
            {
                pApp->cEntry.accessible_desc = g_strdup (sIconDesc);
            }

            g_signal_emit (G_OBJECT (self), INDICATOR_OBJECT_SIGNAL_ACCESSIBLE_DESC_UPDATE_ID, 0, &(pApp->cEntry), TRUE);
        }

        g_free (sIconName);
        g_free (sIconDesc);
    }

    nComparison = g_strcmp0 (sSignalName, "ApplicationIconThemePathChanged");

    if (nComparison == 0)
    {
        gint nPosition = 0;
        gchar *sIconThemePath = NULL;
        g_variant_get (pParameters, "(is)", &nPosition, &sIconThemePath);
        ApplicationEntry *pApp = (ApplicationEntry*) g_list_nth_data (self->pPrivate->lApplications, nPosition);

        if (pApp == NULL)
        {
            g_warning ("Unable to find application at position: %d", nPosition);

            return;
        }

        nComparison = g_strcmp0 (sIconThemePath, pApp->sIconThemePath);

        if (nComparison != 0)
        {
            if (pApp->sIconThemePath != NULL)
            {
                themeDirUnref (self, pApp->sIconThemePath);
                g_free (pApp->sIconThemePath);
                pApp->sIconThemePath = NULL;
            }

            if (sIconThemePath != NULL && sIconThemePath[0] != '\0')
            {
                pApp->sIconThemePath = g_strdup (sIconThemePath);
                themeDirRef (self, pApp->sIconThemePath);
            }

            if (pApp->sLongName != NULL)
            {
                indicator_image_helper_update (pApp->cEntry.image, pApp->sLongName);
            }
        }

        g_free(sIconThemePath);
    }

    nComparison = g_strcmp0 (sSignalName, "ApplicationLabelChanged");

    if (nComparison == 0)
    {
        gint nPosition = 0;
        gchar *sLabel = NULL;
        gchar *sGuide = NULL;
        g_variant_get (pParameters, "(iss)", &nPosition, &sLabel, &sGuide);
        ApplicationEntry *pApp = (ApplicationEntry*) g_list_nth_data (self->pPrivate->lApplications, nPosition);
        gboolean bSignalReload = FALSE;

        if (pApp == NULL)
        {
            g_warning ("Unable to find application at position: %d", nPosition);

            return;
        }

        if (sLabel == NULL || sLabel[0] == '\0')
        {
            if (pApp->cEntry.label != NULL)
            {
                g_clear_object (&pApp->cEntry.label);
                bSignalReload = TRUE;
            }
        }
        else
        {
            if (pApp->cEntry.label != NULL)
            {
                gtk_label_set_text (pApp->cEntry.label, sLabel);
            }
            else
            {
                pApp->cEntry.label = GTK_LABEL (gtk_label_new (sLabel));
                gtk_widget_set_has_tooltip (GTK_WIDGET (pApp->cEntry.label), TRUE);
                g_signal_connect (pApp->cEntry.label, "query-tooltip", G_CALLBACK (onQueryTooltip), pApp);
                g_object_ref (G_OBJECT (pApp->cEntry.label));
                gtk_widget_show (GTK_WIDGET (pApp->cEntry.label));
                bSignalReload = TRUE;
            }
        }

        if (pApp->sGuide != NULL)
        {
            g_free (pApp->sGuide);
            pApp->sGuide = NULL;
        }

        if (sGuide != NULL && sGuide[0] != '\0')
        {
            pApp->sGuide = g_strdup (sGuide);
        }

        guessLabelSize (pApp);

        if (bSignalReload)
        {
            if (pApp->cEntry.label != NULL)
            {
                gtk_widget_hide (GTK_WIDGET (pApp->cEntry.label));
            }

            if (pApp->cEntry.image != NULL)
            {
                gtk_widget_hide (GTK_WIDGET (pApp->cEntry.image));
            }

            if (pApp->cEntry.menu != NULL)
            {
                gtk_menu_detach (pApp->cEntry.menu);
            }

            g_signal_emit (G_OBJECT (self), INDICATOR_OBJECT_SIGNAL_ENTRY_REMOVED_ID, 0, &(pApp->cEntry), TRUE);

            if (pApp->cEntry.label != NULL)
            {
                gtk_widget_show (GTK_WIDGET (pApp->cEntry.label));
            }

            if (pApp->cEntry.image != NULL)
            {
                if (pApp->sLongName != NULL)
                {
                    indicator_image_helper_update (pApp->cEntry.image, pApp->sLongName);
                }

                gtk_widget_set_visible (GTK_WIDGET (pApp->cEntry.image), pApp->sLongName != NULL);
            }

            g_signal_emit (G_OBJECT(self), INDICATOR_OBJECT_SIGNAL_ENTRY_ADDED_ID, 0, &(pApp->cEntry), TRUE);
        }

        g_free (sLabel);
        g_free (sGuide);
    }

    nComparison = g_strcmp0 (sSignalName, "ApplicationTooltipChanged");

    if (nComparison == 0)
    {
        gint nPosition = 0;
        gchar *sIcon = NULL;
        gchar *sTitle = NULL;
        gchar *sDescription = NULL;
        g_variant_get (pParameters, "(isss)", &nPosition, &sIcon, &sTitle, &sDescription);
        ApplicationEntry *pEntry = (ApplicationEntry*) g_list_nth_data (self->pPrivate->lApplications, nPosition);
        setTooltip (pEntry, sIcon, sTitle, sDescription);
        g_free (sIcon);
        g_free (sTitle);
        g_free (sDescription);
    }

    return;
}

static void onServiceProxy (GObject *pObject G_GNUC_UNUSED, GAsyncResult *pResult, gpointer pUserData)
{
    IndicatorApplication *self = INDICATOR_APPLICATION (pUserData);
    g_return_if_fail (self != NULL);
    GError *pError = NULL;
    GDBusProxy *pProxy = g_dbus_proxy_new_for_bus_finish (pResult, &pError);
    g_clear_object (&self->pPrivate->pServiceProxyCancel);

    if (pError != NULL)
    {
        g_critical ("Could not grab DBus proxy for %s: %s", INDICATOR_APPLICATION_DBUS_ADDR, pError->message);
        g_error_free (pError);

        return;
    }

    self->pPrivate->pServiceProxy = pProxy;
    g_signal_connect (pProxy, "g-signal", G_CALLBACK (onSignal), self);

    if (self->pPrivate->pGetAppsCancel != NULL)
    {
        g_warning ("Already getting applications?  Odd.");

        return;
    }

    self->pPrivate->pGetAppsCancel = g_cancellable_new ();
    g_debug ("Request current apps");
    g_dbus_proxy_call (self->pPrivate->pServiceProxy, "GetApplications", NULL, G_DBUS_CALL_FLAGS_NONE, -1, self->pPrivate->pGetAppsCancel, getApplications, self);

    return;
}

static void onConnected (GDBusConnection *pConnection G_GNUC_UNUSED, const gchar *sName G_GNUC_UNUSED, const gchar *sOwner G_GNUC_UNUSED, gpointer pUserData)
{
    IndicatorApplication * self = INDICATOR_APPLICATION (pUserData);
    g_return_if_fail (self != NULL);
    g_debug ("Connected to Application Indicator Service.");

    if (self->pPrivate->pServiceProxyCancel == NULL && self->pPrivate->pServiceProxy == NULL)
    {
        self->pPrivate->pServiceProxyCancel = g_cancellable_new ();
        g_dbus_proxy_new_for_bus (G_BUS_TYPE_SESSION, G_DBUS_PROXY_FLAGS_NONE, NULL, INDICATOR_APPLICATION_DBUS_ADDR, INDICATOR_APPLICATION_DBUS_OBJ, INDICATOR_APPLICATION_DBUS_IFACE, self->pPrivate->pServiceProxyCancel, onServiceProxy, self);
    }

    return;
}

static void disconnectedHelper (gpointer pData, gpointer pUserData G_GNUC_UNUSED)
{
    ApplicationEntry *pEntry = (ApplicationEntry*) pData;
    pEntry->bOldService = TRUE;

    return;
}

static void disconnectedKillHelper (gpointer pData, gpointer pUserData)
{
    g_return_if_fail (IS_INDICATOR_APPLICATION (pUserData));
    IndicatorApplication *self = INDICATOR_APPLICATION (pUserData);
    ApplicationEntry *pEntry = (ApplicationEntry*) pData;

    if (pEntry->bOldService)
    {
        gint nIndex = g_list_index (self->pPrivate->lApplications, pData);
        onApplicationRemoved (INDICATOR_APPLICATION (pUserData), nIndex);
    }
    return;
}

static gboolean disconnectedKill (gpointer pUserData)
{
    g_return_val_if_fail (IS_INDICATOR_APPLICATION (pUserData), FALSE);
    IndicatorApplication *self = INDICATOR_APPLICATION (pUserData);
    self->pPrivate->nDisconnectKill = 0;
    g_list_foreach (self->pPrivate->lApplications, disconnectedKillHelper, pUserData);

    return FALSE;
}

static void onDisconnected (GDBusConnection *pConnection G_GNUC_UNUSED, const gchar *sName G_GNUC_UNUSED, gpointer pUserData)
{
    IndicatorApplication *self = INDICATOR_APPLICATION (pUserData);
    g_return_if_fail (self != NULL);
    g_list_foreach (self->pPrivate->lApplications, disconnectedHelper, self);
    self->pPrivate->nDisconnectKill = g_timeout_add (250, disconnectedKill, self);
}

static void indicatorApplication_init (IndicatorApplication *self)
{
    self->pPrivate = indicatorApplication_get_instance_private (self);
    self->pPrivate->pServiceProxyCancel = NULL;
    self->pPrivate->pServiceProxy = NULL;
    self->pPrivate->dThemeDirs = NULL;
    self->pPrivate->nDisconnectKill = 0;
    self->pPrivate->nWatch = g_bus_watch_name(G_BUS_TYPE_SESSION, INDICATOR_APPLICATION_DBUS_ADDR, G_BUS_NAME_WATCHER_FLAGS_NONE, onConnected, onDisconnected, self, NULL);
    self->pPrivate->lApplications = NULL;
    self->pPrivate->pConnection = g_bus_get_sync (G_BUS_TYPE_SESSION, NULL, NULL);
    self->pPrivate->dThemeDirs = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, NULL);
    self->pPrivate->pGetAppsCancel = NULL;
}
