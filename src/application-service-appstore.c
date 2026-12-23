#include <libayatana-indicator/indicator-object.h>
#include <libayatana-appindicator-glib/ayatana-appindicator.h>
#include <libayatana-appindicator-glib/ayatana-appindicator-enum-types.h>
#include "application-service-appstore.h"
#include "dbus-shared.h"
#include "ayatana-application-service-xml.h"

G_DEFINE_TYPE_WITH_PRIVATE (ApplicationServiceAppstore, application_service_appstore, G_TYPE_OBJECT)

#define STATE2STRING(eState) ((eState) == VISIBLE_STATE_HIDDEN ? "hidden" : "visible")

typedef enum
{
    VISIBLE_STATE_HIDDEN,
    VISIBLE_STATE_SHOWN
} VisibleState;

typedef struct
{
    gchar *sId;
    gchar *sCategory;
    gchar *sDbusName;
    gchar *sDbusObject;
    ApplicationServiceAppstore *pAppstore;
    GCancellable *pDbusProxyCancel;
    GDBusProxy *pDbusProxy;
    GCancellable *pPropsCancel;
    gboolean bQueuedProps;
    GDBusProxy *pProps;
    gboolean bValidated;
    AppIndicatorStatus eStatus;
    gchar *sIcon;
    gchar *sIconDesc;
    gchar *sAttentionIcon;
    gchar *sAttentionIconDesc;
    gchar *sMenu;
    gchar *sIconThemePath;
    gchar *sLabel;
    gchar *sGuide;
    gchar *sTitle;
    gboolean bCurrentlyFree;
    guint nOrderingIndex;
    VisibleState eVisibleState;
    guint nNameWatcher;
    gchar *sTooltipIcon;
    gchar *sTooltipTitle;
    gchar *sTooltipDescription;
} Application;

static void getAllProperties (Application * app);

static Application* findApplicationByMenu (ApplicationServiceAppstore *self, const gchar *sAddress, const gchar *sMenuObject)
{
    g_return_val_if_fail (self, NULL);
    g_return_val_if_fail (sAddress, NULL);
    g_return_val_if_fail (sMenuObject, NULL);

    for (GList *lApplication = self->pPrivate->lApplications; lApplication != NULL; lApplication = lApplication->next)
    {
        Application *pApplication = lApplication->data;
        gint nAddressComparison = g_strcmp0 (pApplication->sDbusName, sAddress);
        gint nMenuObjectComparison = g_strcmp0 (pApplication->sMenu, sMenuObject);

        if (nAddressComparison == 0 && nMenuObjectComparison == 0)
        {
            return pApplication;
        }
    }

    return NULL;
}

static void busMethodCall (GDBusConnection *pConnection G_GNUC_UNUSED, const gchar *sSender G_GNUC_UNUSED, const gchar *sPath G_GNUC_UNUSED, const gchar *sInterface G_GNUC_UNUSED, const gchar *sMethod, GVariant *pParams, GDBusMethodInvocation *pInvocation, gpointer pUserData)
{
    ApplicationServiceAppstore *self = APPLICATION_SERVICE_APPSTORE (pUserData);
    GVariant *pRetVal = NULL;
    gchar *sDbusAddress = NULL;
    gchar *sDbusMenuObject = NULL;
    gint nComparison = g_strcmp0 (sMethod, "GetApplications");
    gboolean bMethodFound = FALSE;

    if (nComparison == 0)
    {
        bMethodFound = TRUE;
        GVariant *pOut = NULL;
        guint nApplications = g_list_length (self->pPrivate->lApplications);

        if (nApplications > 0)
        {
            GVariantBuilder cBuilder;
            g_variant_builder_init (&cBuilder, G_VARIANT_TYPE ("a(sisosssssssss)"));
            gint nPosition = 0;

            for (GList *lApplication = self->pPrivate->lApplications; lApplication != NULL; lApplication = g_list_next(lApplication))
            {
                Application *pApplication = (Application*) lApplication->data;

                if (pApplication->eVisibleState == VISIBLE_STATE_HIDDEN)
                {
                    continue;
                }

                gchar *sNewIcon = pApplication->sIcon;
                gchar *sNewDesc = pApplication->sIconDesc;

                if (pApplication->eStatus == APP_INDICATOR_STATUS_ATTENTION && pApplication->sAttentionIcon != NULL && pApplication->sAttentionIcon[0] != '\0')
                {
                    sNewIcon = pApplication->sAttentionIcon;
                    sNewDesc = pApplication->sAttentionIconDesc;
                }

                g_variant_builder_add (&cBuilder, "(sisosssssssss)", sNewIcon, nPosition++, pApplication->sDbusName, pApplication->sMenu, pApplication->sIconThemePath, pApplication->sLabel, pApplication->sGuide, sNewDesc != NULL ? sNewDesc : "", pApplication->sId, pApplication->sTitle, pApplication->sTooltipIcon != NULL ? pApplication->sTooltipIcon : "", pApplication->sTooltipTitle != NULL ? pApplication->sTooltipTitle : "", pApplication->sTooltipDescription != NULL ? pApplication->sTooltipDescription : "");
            }

            pOut = g_variant_builder_end (&cBuilder);
        }
        else
        {
            GError *pError = NULL;
            GVariantType *pType = g_variant_type_new ("a(sisosssssssss)");
            pOut = g_variant_parse (pType, "[]", NULL, NULL, &pError);

            if (pError != NULL)
            {
                g_warning ("Unable to parse '[]' as a 'a(sisosssssssss)': %s", pError->message);
                pOut = NULL;
                g_error_free (pError);
            }
        }

        if (pOut != NULL)
        {
            pRetVal =  g_variant_new_tuple (&pOut, 1);
        }
    }

    nComparison = g_strcmp0 (sMethod, "ApplicationScrollEvent");

    if (nComparison == 0)
    {
        bMethodFound = TRUE;
        gchar *sOrientation = NULL;
        gint nDelta = 0;
        guint nDirection = 0;
        g_variant_get (pParams, "(ssiu)", &sDbusAddress, &sDbusMenuObject, &nDelta, &nDirection);

        switch (nDirection)
        {
            case INDICATOR_OBJECT_SCROLL_UP:
            {
                nDelta = -nDelta;
                sOrientation = "vertical";

                break;
            }
            case INDICATOR_OBJECT_SCROLL_DOWN:
            {
                sOrientation = "vertical";

                break;
            }
            case INDICATOR_OBJECT_SCROLL_LEFT:
            {
                nDelta = -nDelta;
                sOrientation = "horizontal";

                break;
            }
            case INDICATOR_OBJECT_SCROLL_RIGHT:
            {
                sOrientation = "horizontal";

                break;
            }
            default:
            {
                g_assert_not_reached ();

                break;
            }
        }

        Application *pApplication = findApplicationByMenu (self, sDbusAddress, sDbusMenuObject);

        if (pApplication != NULL && pApplication->pDbusProxy != NULL && sOrientation != NULL)
        {
            GVariant *pVariant = g_variant_new ("(is)", nDelta, sOrientation);
            g_dbus_proxy_call(pApplication->pDbusProxy, "Scroll", pVariant, G_DBUS_CALL_FLAGS_NONE, -1, NULL, NULL, NULL);
        }
    }

    nComparison = g_strcmp0 (sMethod, "ApplicationSecondaryActivateEvent");

    if (nComparison == 0)
    {
        bMethodFound = TRUE;
        guint nTime = 0;
        g_variant_get (pParams, "(ssu)", &sDbusAddress, &sDbusMenuObject, &nTime);
        Application *pApplication = findApplicationByMenu (self, sDbusAddress, sDbusMenuObject);

        if (pApplication != NULL && pApplication->pDbusProxy != NULL)
        {
            GVariant *pVariant = g_variant_new ("(u)", nTime);
            g_dbus_proxy_call (pApplication->pDbusProxy, "XAyatanaSecondaryActivate", pVariant, G_DBUS_CALL_FLAGS_NONE, -1, NULL, NULL, NULL);
        }
    }

    if (!bMethodFound)
    {
        g_warning ("Calling method '%s' on the indicator service and it's unknown", sMethod);
    }

    g_free (sDbusAddress);
    g_free (sDbusMenuObject);
    g_dbus_method_invocation_return_value (pInvocation, pRetVal);
}

static GDBusInterfaceVTable cInterfaceTable =
{
   .method_call = busMethodCall,
   .get_property = NULL,
   .set_property = NULL
};

static Application* findApplication (ApplicationServiceAppstore *self, const gchar *sAddress, const gchar *sObject)
{
    for (GList *lApplication = self->pPrivate->lApplications; lApplication != NULL; lApplication = g_list_next (lApplication))
    {
        Application *pApplication = (Application*) lApplication->data;
        gint nDbusNameComparison = g_strcmp0 (pApplication->sDbusName, sAddress);
        gint nDbusObjectComparison = g_strcmp0 (pApplication->sDbusObject, sObject);

        if (!nDbusNameComparison && !nDbusObjectComparison)
        {
            return pApplication;
        }
    }

    return NULL;
}

static AppIndicatorStatus stringToStatus (const gchar *sStatus)
{
    GEnumClass *pClass = G_ENUM_CLASS (g_type_class_ref (APP_INDICATOR_TYPE_INDICATOR_STATUS));
    g_return_val_if_fail (pClass != NULL, APP_INDICATOR_STATUS_PASSIVE);
    AppIndicatorStatus eStatus = APP_INDICATOR_STATUS_PASSIVE;
    GEnumValue *pStatus = g_enum_get_value_by_nick (pClass, sStatus);

    if (pStatus == NULL)
    {
        g_warning ("Unrecognized status '%s' assuming passive.", sStatus);
    }
    else
    {
        eStatus = (AppIndicatorStatus) pStatus->value;
    }

    g_type_class_unref (pClass);

    return eStatus;
}

static gint getPosition (Application *pApplication)
{
    GList *lApplication = NULL;
    gint nCount = 0;

    for (lApplication = pApplication->pAppstore->pPrivate->lApplications, nCount = 0; lApplication != NULL; lApplication = g_list_next (lApplication), nCount++)
    {
        if (lApplication->data == pApplication)
        {
            break;
        }

        Application *pThisApplication = (Application*) (lApplication->data);

        if (pThisApplication->eVisibleState == VISIBLE_STATE_HIDDEN)
        {
            nCount--;
        }
    }

    if (lApplication == NULL)
    {
        g_warning ("Unable to find position for app '%s'", pApplication->sId);

        return -1;
    }

    return nCount;
}

static void emitSignal (ApplicationServiceAppstore *self, const gchar *sName, GVariant *pVariant)
{
    GError *pError = NULL;
    g_dbus_connection_emit_signal (self->pPrivate->pBus, NULL, INDICATOR_APPLICATION_DBUS_OBJ, INDICATOR_APPLICATION_DBUS_IFACE, sName, pVariant, &pError);

    if (pError != NULL)
    {
        g_critical ("Unable to send %s signal: %s", sName, pError->message);
        g_error_free (pError);

        return;
    }

    return;
}

static void applyStatus (Application *pApplication)
{
    ApplicationServiceAppstore *self = pApplication->pAppstore;
    VisibleState eGoalState = VISIBLE_STATE_HIDDEN;

    if (pApplication->eStatus != APP_INDICATOR_STATUS_PASSIVE)
    {
        eGoalState = VISIBLE_STATE_SHOWN;
    }

    if (pApplication->eVisibleState == eGoalState && eGoalState == VISIBLE_STATE_HIDDEN)
    {
        return;
    }

    if (pApplication->eVisibleState != eGoalState)
    {
        g_debug ("Changing app '%s' state from %s to %s", pApplication->sId, STATE2STRING (pApplication->eVisibleState), STATE2STRING(eGoalState));
    }

    if (eGoalState == VISIBLE_STATE_HIDDEN)
    {
        gint nPosition = getPosition (pApplication);

        if (nPosition == -1)
        {
            return;
        }

        GVariant *pVariant = g_variant_new ("(i)", nPosition);
        emitSignal (self, "ApplicationRemoved", pVariant);
    }
    else
    {
        gchar *sNewIcon = pApplication->sIcon;
        gchar *sNewDesc = pApplication->sIconDesc;

        if (pApplication->eStatus == APP_INDICATOR_STATUS_ATTENTION && pApplication->sAttentionIcon != NULL && pApplication->sAttentionIcon[0] != '\0')
        {
            sNewIcon = pApplication->sAttentionIcon;
            sNewDesc = pApplication->sAttentionIconDesc;
        }

        if (sNewDesc == NULL)
        {
            sNewDesc = "";
        }

        if (pApplication->eVisibleState == VISIBLE_STATE_HIDDEN)
        {
            gint nPosition = getPosition (pApplication);
            GVariant *pVariant = g_variant_new ("(sisosssssssss)", sNewIcon, nPosition, pApplication->sDbusName, pApplication->sMenu, pApplication->sIconThemePath, pApplication->sLabel, pApplication->sGuide, sNewDesc, pApplication->sId, pApplication->sTitle, pApplication->sTooltipIcon != NULL ? pApplication->sTooltipIcon : "", pApplication->sTooltipTitle != NULL ? pApplication->sTooltipTitle : "", pApplication->sTooltipDescription != NULL ? pApplication->sTooltipDescription : "");
            emitSignal (self, "ApplicationAdded", pVariant);
        }
        else
        {
            gint nPosition = getPosition (pApplication);

            if (nPosition == -1)
            {
                return;
            }

            GVariant *pVariant = g_variant_new ("(iss)", nPosition, sNewIcon, sNewDesc);
            emitSignal (self, "ApplicationIconChanged", pVariant);
            pVariant = g_variant_new ("(iss)", nPosition, pApplication->sLabel != NULL ? pApplication->sLabel : "", pApplication->sGuide != NULL ? pApplication->sGuide : "");
            emitSignal (self, "ApplicationLabelChanged", pVariant);
            pVariant = g_variant_new ("(is)", nPosition, pApplication->sTitle != NULL ? pApplication->sTitle : "");
            emitSignal (self, "ApplicationTitleChanged", pVariant);
            GVariant *pParams = g_variant_new ("(isss)", nPosition, pApplication->sTooltipIcon != NULL ? pApplication->sTooltipIcon : "", pApplication->sTooltipTitle != NULL ? pApplication->sTooltipTitle : "", pApplication->sTooltipDescription != NULL ? pApplication->sTooltipDescription : "");
            emitSignal (self, "ApplicationTooltipChanged", pParams);
        }
    }

    pApplication->eVisibleState = eGoalState;

    return;
}

static void newStatus (Application *pApplication, const gchar *sStatus)
{
    pApplication->eStatus = stringToStatus (sStatus);
    applyStatus (pApplication);

    return;
}

static void onAppReceiveSignal (GDBusProxy *pProxy G_GNUC_UNUSED, gchar *sSenderName G_GNUC_UNUSED, gchar *sSignalName, GVariant *pParameters, gpointer pUserData)
{
    Application *pApplication = (Application*) pUserData;

    if (!pApplication->bValidated)
    {
        return;
    }

    gint nComparison = g_strcmp0 (sSignalName, "NewIcon");

    if (nComparison == 0)
    {
        getAllProperties (pApplication);
    }

    nComparison = g_strcmp0 (sSignalName, "NewAttentionIcon");

    if (nComparison == 0)
    {
        getAllProperties (pApplication);
    }

    nComparison = g_strcmp0 (sSignalName, "NewTitle");

    if (nComparison == 0)
    {
        getAllProperties (pApplication);
    }

    nComparison = g_strcmp0 (sSignalName, "NewStatus");

    if (nComparison == 0)
    {
        gchar *sStatus = NULL;
        g_variant_get (pParameters, "(s)", &sStatus);
        newStatus (pApplication, sStatus);
        g_free (sStatus);
    }

    nComparison = g_strcmp0 (sSignalName, "NewIconThemePath");

    if (nComparison == 0)
    {
        gchar *sIconThemePath = NULL;
        g_variant_get (pParameters, "(s)", &sIconThemePath);
        nComparison = g_strcmp0 (sIconThemePath, pApplication->sIconThemePath);

        if (nComparison)
        {
            if (pApplication->sIconThemePath != NULL)
            {
                g_free (pApplication->sIconThemePath);
            }

            pApplication->sIconThemePath = g_strdup (sIconThemePath);

            if (pApplication->eVisibleState != VISIBLE_STATE_HIDDEN)
            {
                gint nPosition = getPosition (pApplication);

                if (nPosition == -1)
                {
                    return;
                }

                GVariant *pVariant = g_variant_new ("(is)", nPosition, pApplication->sIconThemePath);
                emitSignal (pApplication->pAppstore, "ApplicationIconThemePathChanged", pVariant);
            }
        }

        g_free (sIconThemePath);
    }

    nComparison = g_strcmp0 (sSignalName, "XAyatanaNewLabel");

    if (nComparison == 0)
    {
        gchar *sLabel = NULL;
        gchar *sGuide = NULL;
        g_variant_get (pParameters, "(ss)", &sLabel, &sGuide);
        gboolean bChanged = FALSE;
        nComparison = g_strcmp0 (pApplication->sLabel, sLabel);

        if (nComparison != 0)
        {
            bChanged = TRUE;

            if (pApplication->sLabel != NULL)
            {
                g_free (pApplication->sLabel);
                pApplication->sLabel = NULL;
            }

            pApplication->sLabel = g_strdup (sLabel);
        }

        nComparison = g_strcmp0 (pApplication->sGuide, sGuide);

        if (nComparison != 0)
        {
            bChanged = TRUE;

            if (pApplication->sGuide != NULL)
            {
                g_free (pApplication->sGuide);
                pApplication->sGuide = NULL;
            }

            pApplication->sGuide = g_strdup (sGuide);
        }

        if (bChanged)
        {
            gint nPosition = getPosition (pApplication);

            if (nPosition == -1)
            {
                return;
            }

            GVariant *pVariant = g_variant_new ("(iss)", nPosition, pApplication->sLabel != NULL ? pApplication->sLabel : "", pApplication->sGuide != NULL ? pApplication->sGuide : "");
            emitSignal (pApplication->pAppstore, "ApplicationLabelChanged", pVariant);
        }

        g_free (sLabel);
        g_free (sGuide);
    }

    nComparison = g_strcmp0 (sSignalName, "NewToolTip");

    if (nComparison == 0)
    {
        getAllProperties (pApplication);
    }

    nComparison = g_strcmp0 (sSignalName, "XAyatanaCloseMenu");

    if (nComparison == 0 && pApplication->eVisibleState != VISIBLE_STATE_HIDDEN)
    {
        gint nPosition = getPosition (pApplication);

        if (nPosition != -1)
        {
            GVariant *pVariant = g_variant_new ("(i)", nPosition);
            emitSignal (pApplication->pAppstore, "ApplicationCloseMenu", pVariant);
        }
    }
}

static void applicationFree (Application *pApplication)
{
    if (pApplication == NULL)
    {
        return;
    }

    g_debug ("Application free '%s'", pApplication->sId);

    if (pApplication->bCurrentlyFree)
    {
        return;
    }

    pApplication->bCurrentlyFree = TRUE;
    pApplication->pAppstore->pPrivate->lApplications = g_list_remove (pApplication->pAppstore->pPrivate->lApplications, pApplication);

    if (pApplication->nNameWatcher != 0)
    {
        GDBusConnection *pConnection = g_dbus_proxy_get_connection (pApplication->pDbusProxy);
        g_dbus_connection_signal_unsubscribe (pConnection, pApplication->nNameWatcher);
        pApplication->nNameWatcher = 0;
    }

    g_clear_object (&pApplication->pProps);

    if (pApplication->pPropsCancel != NULL)
    {
        g_cancellable_cancel (pApplication->pPropsCancel);
        g_clear_object (&pApplication->pPropsCancel);
    }

    g_clear_object (&pApplication->pDbusProxy);

    if (pApplication->pDbusProxyCancel != NULL)
    {
        g_cancellable_cancel (pApplication->pDbusProxyCancel);
        g_clear_object (&pApplication->pDbusProxyCancel);
    }

    if (pApplication->sId != NULL)
    {
        g_free (pApplication->sId);
    }

    if (pApplication->sCategory != NULL)
    {
        g_free (pApplication->sCategory);
    }

    if (pApplication->sDbusName != NULL)
    {
        g_free (pApplication->sDbusName);
    }
    if (pApplication->sDbusObject != NULL)
    {
        g_free (pApplication->sDbusObject);
    }

    if (pApplication->sIcon != NULL)
    {
        g_free (pApplication->sIcon);
    }

    if (pApplication->sIconDesc != NULL)
    {
        g_free (pApplication->sIconDesc);
    }

    if (pApplication->sAttentionIcon != NULL)
    {
        g_free (pApplication->sAttentionIcon);
    }

    if (pApplication->sAttentionIconDesc != NULL)
    {
        g_free (pApplication->sAttentionIconDesc);
    }

    if (pApplication->sMenu != NULL)
    {
        g_free (pApplication->sMenu);
    }

    if (pApplication->sIconThemePath != NULL)
    {
        g_free (pApplication->sIconThemePath);
    }

    if (pApplication->sLabel != NULL)
    {
        g_free (pApplication->sLabel);
    }

    if (pApplication->sGuide != NULL)
    {
        g_free (pApplication->sGuide);
    }

    if (pApplication->sTitle != NULL)
    {
        g_free (pApplication->sTitle);
    }

    g_free (pApplication->sTooltipIcon);
    g_free (pApplication->sTooltipTitle);
    g_free (pApplication->sTooltipDescription);
    g_free (pApplication);
}

static void applicationDied (Application *pApplication)
{
    g_debug ("Application proxy destroyed '%s'", pApplication->sId);
    pApplication->eStatus = APP_INDICATOR_STATUS_PASSIVE;
    applyStatus (pApplication);
    applicationFree (pApplication);
}

static void onNameChanged (GDBusConnection *pConnection G_GNUC_UNUSED, const gchar *sSenderName G_GNUC_UNUSED, const gchar *sObjectPath G_GNUC_UNUSED, const gchar *sInterface G_GNUC_UNUSED, const gchar *sSignalName G_GNUC_UNUSED, GVariant *pParameters, gpointer pUserData)
{
    Application *pApplication = (Application*) pUserData;
    gchar *sNewName = NULL;
    g_variant_get (pParameters, "(sss)", NULL, NULL, &sNewName);

    if (sNewName == NULL || sNewName[0] == 0)
    {
        applicationDied (pApplication);
    }

    g_free (sNewName);
}

static void onProps (GObject *pObject G_GNUC_UNUSED, GAsyncResult *pResult, gpointer pUserData)
{
    GError *pError = NULL;
    Application *pApplication = (Application*) pUserData;
    g_return_if_fail (pApplication != NULL);
    GDBusProxy *pProxy = g_dbus_proxy_new_for_bus_finish (pResult, &pError);
    gboolean bMatches = g_error_matches (pError, G_IO_ERROR, G_IO_ERROR_CANCELLED);

    if (bMatches)
    {
        g_error_free (pError);

        return;
    }

    g_clear_object (&pApplication->pPropsCancel);

    if (pError != NULL)
    {
        g_critical ("Could not grab Properties DBus proxy for %s: %s", pApplication->sDbusName, pError->message);
        g_error_free (pError);
        applicationFree (pApplication);

        return;
    }

    pApplication->pProps = pProxy;
    getAllProperties (pApplication);

    return;
}

static void onDdbusProxy (GObject *pObject G_GNUC_UNUSED, GAsyncResult *pResult, gpointer pUserData)
{
    GError *pError = NULL;
    Application *pApplication = (Application*) pUserData;
    g_return_if_fail (pApplication != NULL);
    GDBusProxy *pProxy = g_dbus_proxy_new_for_bus_finish (pResult, &pError);
    gboolean bMatches = g_error_matches (pError, G_IO_ERROR, G_IO_ERROR_CANCELLED);

    if (bMatches)
    {
        g_error_free (pError);

        return;
    }

    g_clear_object (&pApplication->pDbusProxyCancel);

    if (pError != NULL)
    {
        g_critical ("Could not grab DBus proxy for %s: %s", pApplication->sDbusName, pError->message);
        g_error_free (pError);
        applicationFree (pApplication);

        return;
    }

    pApplication->pDbusProxy = pProxy;
    const gchar *sName = g_dbus_proxy_get_name (pProxy);
    GDBusConnection *pConnection = g_dbus_proxy_get_connection (pProxy);
    pApplication->nNameWatcher = g_dbus_connection_signal_subscribe (pConnection, "org.freedesktop.DBus", "org.freedesktop.DBus", "NameOwnerChanged", "/org/freedesktop/DBus", sName, G_DBUS_SIGNAL_FLAGS_NONE, onNameChanged, pApplication, NULL);
    g_signal_connect (pProxy, "g-signal", G_CALLBACK (onAppReceiveSignal), pApplication);
    pApplication->pPropsCancel = g_cancellable_new ();
    g_dbus_proxy_new (pConnection, G_DBUS_PROXY_FLAGS_NONE, NULL, pApplication->sDbusName, pApplication->sDbusObject, "org.freedesktop.DBus.Properties", pApplication->pPropsCancel, onProps, pApplication);
}

static gint appSorter (gconstpointer p1, gconstpointer p2, gpointer pUserData G_GNUC_UNUSED)
{
    const Application *pApp1 = p1;
    const Application *pApp2 = p2;

    if (pApp1->nOrderingIndex > pApp2->nOrderingIndex)
    {
        return -1;
    }

    if (pApp1->nOrderingIndex < pApp2->nOrderingIndex)
    {
        return 1;
    }

    return 0;
}

void applicationServiceAppstoreApplicationAdd (ApplicationServiceAppstore *self, const gchar *sDbusName, const gchar *sDbusObject)
{
    g_debug ("Adding new application: %s:%s", sDbusName, sDbusObject);
    g_return_if_fail (IS_APPLICATION_SERVICE_APPSTORE (self));
    g_return_if_fail (sDbusName != NULL && sDbusName[0] != '\0');
    g_return_if_fail (sDbusObject != NULL && sDbusObject[0] != '\0');
    Application *pApplication = findApplication (self, sDbusName, sDbusObject);

    if (pApplication != NULL)
    {
        g_debug ("Application already exists, re-requesting properties.");
        getAllProperties (pApplication);

        return;
    }

    pApplication = g_new0 (Application, 1);
    pApplication->bValidated = FALSE;
    pApplication->sDbusName = g_strdup (sDbusName);
    pApplication->sDbusObject = g_strdup (sDbusObject);
    pApplication->pAppstore = self;
    pApplication->eStatus = APP_INDICATOR_STATUS_PASSIVE;
    pApplication->sIcon = NULL;
    pApplication->sAttentionIcon = NULL;
    pApplication->sMenu = NULL;
    pApplication->sIconThemePath = NULL;
    pApplication->sLabel = NULL;
    pApplication->sGuide = NULL;
    pApplication->sTitle = NULL;
    pApplication->bCurrentlyFree = FALSE;
    pApplication->nOrderingIndex = 0;
    pApplication->eVisibleState = VISIBLE_STATE_HIDDEN;
    pApplication->nNameWatcher = 0;
    pApplication->pPropsCancel = NULL;
    pApplication->pProps = NULL;
    pApplication->bQueuedProps = FALSE;
    pApplication->sTooltipIcon = NULL;
    pApplication->sTooltipTitle = NULL;
    pApplication->sTooltipDescription = NULL;
    pApplication->pDbusProxyCancel = g_cancellable_new ();
    g_dbus_proxy_new_for_bus(G_BUS_TYPE_SESSION, G_DBUS_PROXY_FLAGS_NONE, NULL, pApplication->sDbusName, pApplication->sDbusObject, "org.kde.StatusNotifierItem", pApplication->pDbusProxyCancel, onDdbusProxy, pApplication);
    pApplication->pAppstore->pPrivate->lApplications = g_list_insert_sorted_with_data (pApplication->pAppstore->pPrivate->lApplications, pApplication, appSorter, NULL);
}

static void applicationServiceAppstoreDispose (GObject *pObject)
{
    ApplicationServiceAppstore *self = APPLICATION_SERVICE_APPSTORE (pObject);

    while (self->pPrivate->lApplications != NULL)
    {
        GList *pLink = self->pPrivate->lApplications;
        Application *pApplication = pLink->data;
        pApplication->eStatus = APP_INDICATOR_STATUS_PASSIVE;
        applyStatus (pApplication);
        self->pPrivate->lApplications = g_list_delete_link (self->pPrivate->lApplications, pLink);
        applicationFree (pApplication);
    }

    if (self->pPrivate->nDbusRegistration != 0)
    {
        g_dbus_connection_unregister_object (self->pPrivate->pBus, self->pPrivate->nDbusRegistration);
        self->pPrivate->nDbusRegistration = 0;
    }

    g_clear_object (&self->pPrivate->pBus);

    if (self->pPrivate->pBusCancel != NULL)
    {
        g_cancellable_cancel (self->pPrivate->pBusCancel);
        g_clear_object (&self->pPrivate->pBusCancel);
    }

    G_OBJECT_CLASS (application_service_appstore_parent_class)->dispose (pObject);
}

static void applicationServiceAppstoreFinalize (GObject *pObject)
{
    ApplicationServiceAppstore *self = APPLICATION_SERVICE_APPSTORE (pObject);
    g_clear_object (&self->pPrivate->pSettings);

    G_OBJECT_CLASS (application_service_appstore_parent_class)->finalize (pObject);
}

static void application_service_appstore_class_init (ApplicationServiceAppstoreClass *pClass)
{
    GObjectClass *pObjectClass = G_OBJECT_CLASS (pClass);
    pObjectClass->dispose = applicationServiceAppstoreDispose;
    pObjectClass->finalize = applicationServiceAppstoreFinalize;
}

static void onGetBus (GObject *pObject G_GNUC_UNUSED, GAsyncResult *pResult, gpointer pUserData)
{
    GError *pError = NULL;
    GDBusConnection *pConnection = g_bus_get_finish (pResult, &pError);

    if (pError != NULL)
    {
        g_critical ("OMG! Unable to get a connection to DBus: %s", pError->message);
        g_error_free (pError);

        return;
    }

    ApplicationServiceAppstore *self = APPLICATION_SERVICE_APPSTORE (pUserData);

    g_warn_if_fail (self->pPrivate->pBus == NULL);
    self->pPrivate->pBus = pConnection;
    g_clear_object (&self->pPrivate->pBusCancel);
    self->pPrivate->nDbusRegistration = g_dbus_connection_register_object (self->pPrivate->pBus, INDICATOR_APPLICATION_DBUS_OBJ, (GDBusInterfaceInfo*) &org_ayatana_indicator_application_service_interface, &cInterfaceTable, pUserData, NULL, &pError);

    if (pError != NULL)
    {
        g_critical ("Unable to register the object to DBus: %s", pError->message);
        g_error_free (pError);

        return;
    }
}

static void application_service_appstore_init (ApplicationServiceAppstore *self)
{
    self->pPrivate = application_service_appstore_get_instance_private (self);
    self->pPrivate->lApplications = NULL;
    self->pPrivate->pBusCancel = NULL;
    self->pPrivate->nDbusRegistration = 0;
    self->pPrivate->pSettings = g_settings_new ("org.ayatana.appindicator");
    self->pPrivate->pBusCancel = g_cancellable_new ();
    g_bus_get (G_BUS_TYPE_SESSION, self->pPrivate->pBusCancel, onGetBus, self);
}

static AppIndicatorCategory stringToCategory (const gchar *sCategory)
{
    GEnumClass *pClass = G_ENUM_CLASS (g_type_class_ref (APP_INDICATOR_TYPE_INDICATOR_CATEGORY));
    g_return_val_if_fail (pClass != NULL, APP_INDICATOR_CATEGORY_OTHER);
    AppIndicatorCategory eCategory = APP_INDICATOR_CATEGORY_OTHER;
    GEnumValue *pCategory = g_enum_get_value_by_nick (pClass, sCategory);

    if (pCategory == NULL)
    {
        g_warning ("Unrecognized status '%s' assuming other.", sCategory);
    }
    else
    {
        eCategory = (AppIndicatorCategory) pCategory->value;
    }

    g_type_class_unref (pClass);

    return eCategory;
}

static void onGotAllProperties (GObject *pObject, GAsyncResult *pResult, gpointer pUserData)
{
    Application *pApplication = (Application*) pUserData;
    g_return_if_fail (pApplication != NULL);
    GError *pError = NULL;
    GVariant *pMenu = NULL;
    GVariant *pId = NULL;
    GVariant *pCategory = NULL;
    GVariant *pStatus = NULL;
    GVariant *pIconName = NULL;
    GVariant *pAttentionIconName = NULL;
    GVariant *pIconDesc = NULL;
    GVariant *pAttentionIconDesc = NULL;
    GVariant *pIconThemePath = NULL;
    GVariant *pIndex = NULL;
    GVariant *pLabel = NULL;
    GVariant *pGuide = NULL;
    GVariant *pTitle = NULL;
    GVariant *pTooltip = NULL;
    GVariant *pProperties = g_dbus_proxy_call_finish (G_DBUS_PROXY (pObject), pResult, &pError);
    gboolean bCancelled = g_error_matches (pError, G_IO_ERROR, G_IO_ERROR_CANCELLED);

    if (bCancelled)
    {
        g_error_free (pError);

        return;
    }

    g_clear_object (&pApplication->pPropsCancel);

    if (pError != NULL)
    {
        g_critical ("Could not grab DBus properties for %s: %s", pApplication->sDbusName, pError->message);
        g_error_free (pError);

        if (!pApplication->bValidated)
        {
            applicationFree (pApplication);
        }

        return;
    }

    GVariantIter *pIter = NULL;
    const gchar *sName = NULL;
    GVariant *pValue = NULL;
    g_variant_get (pProperties, "(a{sv})", &pIter);
    gboolean bUnpacked = g_variant_iter_loop (pIter, "{&sv}", &sName, &pValue);

    while (bUnpacked)
    {
        gint nComparison = g_strcmp0 (sName, "Menu");

        if (nComparison == 0)
        {
            pMenu = g_variant_ref (pValue);
        }

        nComparison = g_strcmp0 (sName, "Id");

        if (nComparison == 0)
        {
            pId = g_variant_ref (pValue);
        }

        nComparison = g_strcmp0 (sName, "Category");

        if (nComparison == 0)
        {
            pCategory = g_variant_ref (pValue);
        }

        nComparison = g_strcmp0 (sName, "Status");

        if (nComparison == 0)
        {
            pStatus = g_variant_ref (pValue);
        }

        nComparison = g_strcmp0 (sName, "IconName");

        if (nComparison == 0)
        {
            pIconName = g_variant_ref (pValue);
        }

        nComparison = g_strcmp0 (sName, "IconAccessibleDesc");

        if (nComparison == 0)
        {
            pIconDesc = g_variant_ref (pValue);
        }

        nComparison = g_strcmp0 (sName, "AttentionIconName");

        if (nComparison == 0)
        {
            pAttentionIconName = g_variant_ref (pValue);
        }

        nComparison = g_strcmp0 (sName, "AttentionAccessibleDesc");

        if (nComparison == 0)
        {
            pAttentionIconDesc = g_variant_ref (pValue);
        }

        nComparison = g_strcmp0 (sName, "IconThemePath");

        if (nComparison == 0)
        {
            pIconThemePath = g_variant_ref (pValue);
        }

        nComparison = g_strcmp0 (sName, "XAyatanaOrderingIndex");

        if (nComparison == 0)
        {
            pIndex = g_variant_ref (pValue);
        }

        nComparison = g_strcmp0 (sName, "XAyatanaLabel");

        if (nComparison == 0)
        {
            pLabel = g_variant_ref (pValue);
        }

        nComparison = g_strcmp0 (sName, "XAyatanaLabelGuide");

        if (nComparison == 0)
        {
            pGuide = g_variant_ref (pValue);
        }

        nComparison = g_strcmp0 (sName, "Title");

        if (nComparison == 0)
        {
            pTitle = g_variant_ref (pValue);
        }

        nComparison = g_strcmp0 (sName, "ToolTip");

        if (nComparison == 0)
        {
            pTooltip = g_variant_ref (pValue);
        }

        bUnpacked = g_variant_iter_loop (pIter, "{&sv}", &sName, &pValue);
    }

    g_variant_iter_free (pIter);
    g_variant_unref (pProperties);

    if (pMenu == NULL || pId == NULL || pCategory == NULL || pStatus == NULL || pIconName == NULL)
    {
        g_warning ("Notification Item on object %s of %s doesn't have enough properties.", pApplication->sDbusObject, pApplication->sDbusName);

        if (!pApplication->bValidated)
        {
            applicationFree (pApplication);
        }
    }
    else
    {
        pApplication->bValidated = TRUE;
        g_free (pApplication->sId);
        g_free (pApplication->sCategory);
        g_free (pApplication->sIcon);
        g_free (pApplication->sMenu);
        pApplication->sId = g_variant_dup_string (pId, NULL);
        pApplication->sCategory = g_variant_dup_string (pCategory, NULL);
        const gchar *sStatus = g_variant_get_string (pStatus, NULL);
        pApplication->eStatus = stringToStatus (sStatus);
        pApplication->sIcon = g_variant_dup_string (pIconName, NULL);
        pApplication->sMenu = g_variant_dup_string (pMenu, NULL);
        g_free (pApplication->sIconDesc);

        if (pIconDesc != NULL)
        {
            pApplication->sIconDesc = g_variant_dup_string (pIconDesc, NULL);
        }
        else
        {
            pApplication->sIconDesc = g_strdup ("");
        }

        g_free (pApplication->sAttentionIcon);

        if (pAttentionIconName != NULL)
        {
            pApplication->sAttentionIcon = g_variant_dup_string (pAttentionIconName, NULL);
        }
        else
        {
            pApplication->sAttentionIcon = g_strdup ("");
        }

        g_free (pApplication->sAttentionIconDesc);

        if (pAttentionIconDesc != NULL)
        {
            pApplication->sAttentionIconDesc = g_variant_dup_string (pAttentionIconDesc, NULL);
        }
        else
        {
            pApplication->sAttentionIconDesc = g_strdup ("");
        }

        g_free (pApplication->sIconThemePath);

        if (pIconThemePath != NULL)
        {
            pApplication->sIconThemePath = g_variant_dup_string (pIconThemePath, NULL);
        }
        else
        {
            pApplication->sIconThemePath = g_strdup ("");
        }

        GVariant *pOverrides = g_settings_get_value (pApplication->pAppstore->pPrivate->pSettings, "ordering-index-overrides");
        gint nOrderingIndexOverride = 0;
        gboolean bOrderingIndexOverride = g_variant_lookup (pOverrides, pApplication->sId, "i", &nOrderingIndexOverride);
        g_variant_unref (pOverrides);

        if (!bOrderingIndexOverride)
        {
            guint32 nIndex = 0;

            if (pIndex != NULL)
            {
                gboolean bUint32 = g_variant_is_of_type (pIndex, G_VARIANT_TYPE_UINT32);

                if (bUint32)
                {
                    nIndex = g_variant_get_uint32 (pIndex);
                }
            }

            if (nIndex == 0)
            {
                AppIndicatorCategory eCategory = stringToCategory (pApplication->sCategory);
                guint32 nCategory = 0;

                switch (eCategory)
                {
                    case APP_INDICATOR_CATEGORY_OTHER:
                    {
                        nCategory = 160;

                        break;
                    }
                    case APP_INDICATOR_CATEGORY_APPLICATION_STATUS:
                    {
                        nCategory = 128;

                        break;
                    }
                    case APP_INDICATOR_CATEGORY_COMMUNICATIONS:
                    {
                        nCategory = 96;

                        break;
                    }
                    case APP_INDICATOR_CATEGORY_SYSTEM_SERVICES:
                    {
                        nCategory = 64;

                        break;
                    }
                    case APP_INDICATOR_CATEGORY_HARDWARE:
                    {
                        nCategory = 32;

                        break;
                    }
                    default:
                    {
                        g_warning ("Got an undefined category: %d", nCategory);
                        nCategory = 0;

                        break;
                    }
                }

                guint32 nFirst = 0;
                guint32 nSecond = 0;
                guint32 nThird = 0;

                if (pApplication->sId != NULL)
                {
                    if (pApplication->sId[0] != '\0')
                    {
                        nFirst = pApplication->sId[0];

                        if (pApplication->sId[1] != '\0')
                        {
                            nSecond = pApplication->sId[1];

                            if (pApplication->sId[2] != '\0')
                            {
                                nThird = pApplication->sId[2];
                            }
                        }
                    }
                }

                pApplication->nOrderingIndex = (((((nCategory * 256) + nFirst) * 256) + nSecond) * 256) + nThird;
            }
            else
            {
                pApplication->nOrderingIndex = nIndex;
            }
        }
        else
        {
            pApplication->nOrderingIndex = nOrderingIndexOverride;
        }

        pApplication->pAppstore->pPrivate->lApplications = g_list_sort_with_data (pApplication->pAppstore->pPrivate->lApplications, appSorter, NULL);
        g_free (pApplication->sLabel);

        if (pLabel != NULL)
        {
            pApplication->sLabel = g_variant_dup_string (pLabel, NULL);
        }
        else
        {
            pApplication->sLabel = g_strdup ("");
        }

        g_free (pApplication->sGuide);

        if (pGuide != NULL)
        {
            pApplication->sGuide = g_variant_dup_string (pGuide, NULL);
        }
        else
        {
            pApplication->sGuide = g_strdup ("");
        }

        g_free (pApplication->sTitle);

        if (pTitle != NULL)
        {
            pApplication->sTitle = g_variant_dup_string (pTitle, NULL);
        }
        else
        {
            pApplication->sTitle = g_strdup ("");
        }

        g_free (pApplication->sTooltipIcon);
        g_free (pApplication->sTooltipTitle);
        g_free (pApplication->sTooltipDescription);

        if (pTooltip != NULL)
        {
            g_variant_get (pTooltip, "(sa(iiay)ss)", &pApplication->sTooltipIcon, NULL, &pApplication->sTooltipTitle, &pApplication->sTooltipDescription);
        }
        else
        {
            pApplication->sTooltipIcon = g_strdup ("");
            pApplication->sTooltipTitle = g_strdup ("");
            pApplication->sTooltipDescription = g_strdup ("");
        }

        applyStatus (pApplication);

        if (pApplication->bQueuedProps)
        {
            getAllProperties (pApplication);
            pApplication->bQueuedProps = FALSE;
        }
    }

    if (pMenu)
    {
        g_variant_unref (pMenu);
    }

    if (pId)
    {
        g_variant_unref (pId);
    }

    if (pCategory)
    {
        g_variant_unref (pCategory);
    }

    if (pStatus)
    {
        g_variant_unref (pStatus);
    }

    if (pIconName)
    {
        g_variant_unref (pIconName);
    }

    if (pIconDesc)
    {
        g_variant_unref (pIconDesc);
    }

    if (pAttentionIconName)
    {
        g_variant_unref (pAttentionIconName);
    }

    if (pAttentionIconDesc)
    {
        g_variant_unref (pAttentionIconDesc);
    }

    if (pIconThemePath)
    {
        g_variant_unref (pIconThemePath);
    }

    if (pIndex)
    {
        g_variant_unref (pIndex);
    }

    if (pLabel)
    {
        g_variant_unref (pLabel);
    }

    if (pGuide)
    {
        g_variant_unref (pGuide);
    }

    if (pTitle)
    {
        g_variant_unref (pTitle);
    }

    if (pTooltip)
    {
        g_variant_unref (pTooltip);
    }
}

static void getAllProperties (Application *pApplication)
{
    if (pApplication->pProps != NULL && pApplication->pPropsCancel == NULL)
    {
        pApplication->pPropsCancel = g_cancellable_new ();
        GVariant *pInterface = g_variant_new ("(s)", "org.kde.StatusNotifierItem");
        g_dbus_proxy_call (pApplication->pProps, "GetAll", pInterface, G_DBUS_CALL_FLAGS_NONE, -1, pApplication->pPropsCancel, onGotAllProperties, pApplication);
    }
    else
    {
        g_debug ("Queuing a properties check");
        pApplication->bQueuedProps = TRUE;
    }
}

gchar** applicationServiceAppstoreApplicationGetList (ApplicationServiceAppstore *self)
{
    guint nLength = g_list_length (self->pPrivate->lApplications);
    gchar **lOut = g_new (gchar*, nLength + 1);
    GList *lApplication = NULL;
    gchar **pOut = NULL;

    for (lApplication = self->pPrivate->lApplications, pOut = lOut; lApplication != NULL; lApplication = g_list_next(lApplication), ++pOut)
    {
        Application * pApplication = (Application*) lApplication->data;
        *pOut = g_strdup_printf ("%s%s", pApplication->sDbusName, pApplication->sDbusObject);
    }

    *pOut = 0;

    return lOut;
}

ApplicationServiceAppstore* application_service_appstore_new (void)
{
    GObject *pObject = g_object_new (APPLICATION_SERVICE_APPSTORE_TYPE, NULL);
    ApplicationServiceAppstore *self = APPLICATION_SERVICE_APPSTORE (pObject);

    return self;
}
