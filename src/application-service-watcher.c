#include "application-service-watcher.h"
#include "ayatana-notification-watcher-xml.h"

enum
{
    PROP_0,
    PROP_PROTOCOL_VERSION,
    PROP_IS_STATUS_NOTIFIER_HOST_REGISTERED,
    PROP_REGISTERED_STATUS_NOTIFIER_ITEMS
};

enum
{
    STATUS_NOTIFIER_ITEM_REGISTERED,
    STATUS_NOTIFIER_ITEM_UNREGISTERED,
    STATUS_NOTIFIER_HOST_REGISTERED,
    LAST_SIGNAL
};

static guint signals[LAST_SIGNAL] = { 0 };

G_DEFINE_TYPE_WITH_PRIVATE (ApplicationServiceWatcher, application_service_watcher, G_TYPE_OBJECT)

static void onMethodCall (GDBusConnection *pConnection G_GNUC_UNUSED, const gchar *sSender G_GNUC_UNUSED, const gchar *sObjectPath G_GNUC_UNUSED, const gchar *sInterfaceName G_GNUC_UNUSED, const gchar *sMethodName, GVariant *pParameters, GDBusMethodInvocation *pInvocation, gpointer pUserData)
{
    ApplicationServiceWatcher *self = APPLICATION_SERVICE_WATCHER (pUserData);
    gint nComparison = g_strcmp0 (sMethodName, "RegisterStatusNotifierItem");

    if (nComparison == 0)
    {
        const gchar *sService = NULL;
        g_variant_get (pParameters, "(&s)", &sService);

        if (sService[0] == '/')
        {
            const gchar *sMethodSender = g_dbus_method_invocation_get_sender (pInvocation);
            applicationServiceAppstoreApplicationAdd (self->pPrivate->pAppstore, sMethodSender, sService);
        }
        else
        {
            applicationServiceAppstoreApplicationAdd (self->pPrivate->pAppstore, sService, "/StatusNotifierItem");
        }

        g_dbus_method_invocation_return_value (pInvocation, NULL);

        return;
    }

    nComparison = g_strcmp0 (sMethodName, "RegisterStatusNotifierHost");

    if (nComparison == 0)
    {
        g_dbus_method_invocation_return_error (pInvocation, G_DBUS_ERROR, G_DBUS_ERROR_FAILED, "RegisterStatusNotifierHost is not implemented");

        return;
    }

    g_dbus_method_invocation_return_error (pInvocation, G_DBUS_ERROR, G_DBUS_ERROR_UNKNOWN_METHOD, "Unknown method '%s'", sMethodName);
}

static GVariant* onGetProperty (GDBusConnection *pConnection G_GNUC_UNUSED, const gchar *sSender G_GNUC_UNUSED, const gchar *sObjectPath G_GNUC_UNUSED, const gchar *sInterfaceName G_GNUC_UNUSED, const gchar *sPropertyName, GError **pError, gpointer pUserData)
{
    ApplicationServiceWatcher *self = APPLICATION_SERVICE_WATCHER (pUserData);
    gint nComparison = g_strcmp0 (sPropertyName, "ProtocolVersion");

    if (nComparison == 0)
    {
        GVariant *pVersion = g_variant_new_int32 (0);

        return pVersion;
    }

    nComparison = g_strcmp0 (sPropertyName, "IsStatusNotifierHostRegistered");

    if (nComparison == 0)
    {
        GVariant *pRegistered = g_variant_new_boolean (TRUE);

        return pRegistered;
    }

    nComparison = g_strcmp0 (sPropertyName, "RegisteredStatusNotifierItems");

    if (nComparison == 0)
    {
        gchar **lItems = applicationServiceAppstoreApplicationGetList (self->pPrivate->pAppstore);
        GVariant *pItems = g_variant_new_strv ((const gchar * const *) lItems, -1);
        g_strfreev (lItems);

        return pItems;
    }

    g_set_error (pError, G_DBUS_ERROR, G_DBUS_ERROR_UNKNOWN_PROPERTY, "Unknown property '%s'", sPropertyName);

    return NULL;
}

static const GDBusInterfaceVTable cInterfaceTable =
{
    .method_call = onMethodCall,
    .get_property = onGetProperty
};

static void onBusAcquired (GDBusConnection *pConnection, const gchar *sName G_GNUC_UNUSED, gpointer pUserData)
{
    ApplicationServiceWatcher *self = APPLICATION_SERVICE_WATCHER (pUserData);
    GError *pError = NULL;

    if (self->pPrivate->pConnection != NULL)
    {
        if (self->pPrivate->nDbusRegistration != 0)
        {
            g_dbus_connection_unregister_object (self->pPrivate->pConnection, self->pPrivate->nDbusRegistration);
            self->pPrivate->nDbusRegistration = 0;
        }

        g_clear_object (&self->pPrivate->pConnection);
    }

    self->pPrivate->pConnection = g_object_ref (pConnection);
    self->pPrivate->nDbusRegistration = g_dbus_connection_register_object (pConnection, "/StatusNotifierWatcher", (GDBusInterfaceInfo*) &org_kde_status_notifier_watcher_interface, &cInterfaceTable, self, NULL, &pError);

    if (pError != NULL)
    {
        g_warning ("Unable to register the StatusNotifierWatcher object: %s", pError->message);
        g_error_free (pError);
    }
}

static void onNameAcquired (GDBusConnection *pConnection G_GNUC_UNUSED, const gchar *sName, gpointer pUserData G_GNUC_UNUSED)
{
    g_debug ("Acquired D-Bus name '%s'", sName);
}

static void onNameLost (GDBusConnection *pConnection G_GNUC_UNUSED, const gchar *sName, gpointer pUserData G_GNUC_UNUSED)
{
    g_warning ("Unable to acquire D-Bus name '%s'", sName);
}

static void application_service_watcher_init (ApplicationServiceWatcher *self)
{
    self->pPrivate = application_service_watcher_get_instance_private (self);
    self->pPrivate->pAppstore = NULL;
    self->pPrivate->pConnection = NULL;
    self->pPrivate->nDbusRegistration = 0;
    self->pPrivate->nNameOwnership = g_bus_own_name (G_BUS_TYPE_SESSION, "org.kde.StatusNotifierWatcher", G_BUS_NAME_OWNER_FLAGS_DO_NOT_QUEUE, onBusAcquired, onNameAcquired, onNameLost, self, NULL);
}

static void applicationServiceWatcherDispose (GObject *pObject)
{
    ApplicationServiceWatcher *self = APPLICATION_SERVICE_WATCHER (pObject);

    if (self->pPrivate->nDbusRegistration != 0 && self->pPrivate->pConnection != NULL)
    {
        g_dbus_connection_unregister_object (self->pPrivate->pConnection, self->pPrivate->nDbusRegistration);
        self->pPrivate->nDbusRegistration = 0;
    }

    if (self->pPrivate->nNameOwnership != 0)
    {
        g_bus_unown_name (self->pPrivate->nNameOwnership);
        self->pPrivate->nNameOwnership = 0;
    }

    g_clear_object (&self->pPrivate->pConnection);
    g_clear_object (&self->pPrivate->pAppstore);

    G_OBJECT_CLASS (application_service_watcher_parent_class)->dispose (pObject);
}

static void applicationServiceWatcherFinalize (GObject *pObject)
{
    G_OBJECT_CLASS (application_service_watcher_parent_class)->finalize (pObject);
}

static void applicationServiceWatcherSetProperty (GObject *pObject G_GNUC_UNUSED, guint nProperty G_GNUC_UNUSED, const GValue *pValue G_GNUC_UNUSED, GParamSpec *pSpec G_GNUC_UNUSED)
{
}

static void applicationServiceWatcherGetProperty (GObject *pObject, guint nProperty, GValue *pValue, GParamSpec *pSpec G_GNUC_UNUSED)
{
    ApplicationServiceWatcher *self = APPLICATION_SERVICE_WATCHER (pObject);

    switch (nProperty)
    {
        case PROP_PROTOCOL_VERSION:
        {
            g_value_set_int (pValue, 0);

            break;
        }
        case PROP_IS_STATUS_NOTIFIER_HOST_REGISTERED:
        {
            g_value_set_boolean (pValue, TRUE);

            break;
        }
        case PROP_REGISTERED_STATUS_NOTIFIER_ITEMS:
        {
            gchar **lItems = applicationServiceAppstoreApplicationGetList (self->pPrivate->pAppstore);
            g_value_take_boxed (pValue, lItems);

            break;
        }
    }
}

ApplicationServiceWatcher* application_service_watcher_new (ApplicationServiceAppstore *pAppstore)
{
    GObject *pObject = g_object_new (APPLICATION_SERVICE_WATCHER_TYPE, NULL);
    ApplicationServiceWatcher *self = APPLICATION_SERVICE_WATCHER (pObject);
    self->pPrivate->pAppstore = pAppstore;
    g_object_ref (G_OBJECT (self->pPrivate->pAppstore));

    return self;
}

static void application_service_watcher_class_init (ApplicationServiceWatcherClass *pClass)
{
    GObjectClass *pObjectClass = G_OBJECT_CLASS (pClass);
    pObjectClass->dispose = applicationServiceWatcherDispose;
    pObjectClass->finalize = applicationServiceWatcherFinalize;
    pObjectClass->set_property = applicationServiceWatcherSetProperty;
    pObjectClass->get_property = applicationServiceWatcherGetProperty;
    GParamSpec *pSpec = g_param_spec_int ("protocol-version", "Protocol Version", "Which version of the StatusNotifierProtocol this watcher implements", 0, G_MAXINT, 0, G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);
    g_object_class_install_property (pObjectClass, PROP_PROTOCOL_VERSION, pSpec);
    pSpec = g_param_spec_boolean ("is-status-notifier-host-registered", "Is StatusNotifierHost Registered", "True if there is at least one StatusNotifierHost registered", FALSE, G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);
    g_object_class_install_property (pObjectClass, PROP_IS_STATUS_NOTIFIER_HOST_REGISTERED, pSpec);
    pSpec = g_param_spec_boxed ("registered-status-notifier-items", "Registered StatusNotifierItems", "The list of StatusNotifierItems registered to this watcher", G_TYPE_STRV, G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);
    g_object_class_install_property (pObjectClass, PROP_REGISTERED_STATUS_NOTIFIER_ITEMS, pSpec);
    signals[STATUS_NOTIFIER_ITEM_REGISTERED] = g_signal_new ("status-notifier-item-registered", G_TYPE_FROM_CLASS (pClass), G_SIGNAL_RUN_LAST, G_STRUCT_OFFSET (ApplicationServiceWatcherClass, status_notifier_item_registered), NULL, NULL, g_cclosure_marshal_VOID__STRING, G_TYPE_NONE, 1, G_TYPE_STRING, G_TYPE_NONE);
    signals[STATUS_NOTIFIER_ITEM_UNREGISTERED] = g_signal_new ("status-notifier-item-unregistered", G_TYPE_FROM_CLASS (pClass), G_SIGNAL_RUN_LAST, G_STRUCT_OFFSET (ApplicationServiceWatcherClass, status_notifier_item_unregistered), NULL, NULL, g_cclosure_marshal_VOID__STRING, G_TYPE_NONE, 1, G_TYPE_STRING, G_TYPE_NONE);
    signals[STATUS_NOTIFIER_HOST_REGISTERED] = g_signal_new ("status-notifier-host-registered", G_TYPE_FROM_CLASS (pClass), G_SIGNAL_RUN_LAST, G_STRUCT_OFFSET (ApplicationServiceWatcherClass, status_notifier_host_registered), NULL, NULL, g_cclosure_marshal_VOID__VOID, G_TYPE_NONE, 0, G_TYPE_NONE);
}
