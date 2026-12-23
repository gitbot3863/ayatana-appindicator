#include <gio/gio.h>
#include "application-service-appstore.h"
#include "application-service-watcher.h"
#include "dbus-shared.h"

static GMainLoop *pMainLoop = NULL;
static ApplicationServiceAppstore *pAppstore = NULL;
static ApplicationServiceWatcher *pWatcher = NULL;

static void onBusAcquired (GDBusConnection *pConnection G_GNUC_UNUSED, const gchar *sName G_GNUC_UNUSED, gpointer pUserDdata G_GNUC_UNUSED)
{
    g_debug ("Bus Acquired, building objects");
    pAppstore = application_service_appstore_new ();
    pWatcher = application_service_watcher_new (pAppstore);
}

static void onNameAcquired (GDBusConnection *pConnection G_GNUC_UNUSED, const gchar *sName G_GNUC_UNUSED, gpointer pUserDdata G_GNUC_UNUSED)
{
    g_debug ("Name Acquired");
}

static void onNameLost (GDBusConnection *pConnection G_GNUC_UNUSED, const gchar *sName G_GNUC_UNUSED, gpointer pUserDdata G_GNUC_UNUSED)
{
    g_warning ("Name Lost");
    g_main_loop_quit (pMainLoop);
}

int main (int argc G_GNUC_UNUSED, char **argv G_GNUC_UNUSED)
{
    GApplication *pApplication = g_application_new ("org.ayatana.appindicator", G_APPLICATION_DEFAULT_FLAGS);
    GError *pError = NULL;
    gboolean bRegistered = g_application_register (pApplication, NULL, &pError);

    if (!bRegistered)
    {
        gchar *sError = "Unknown error";

        if (pError != NULL)
        {
            sError = pError->message;
        }

        g_warning ("Unable to register application: %s", sError);
        g_clear_error (&pError);
        g_object_unref (pApplication);

        return 1;
    }

    gboolean bRemote = g_application_get_is_remote (pApplication);

    if (bRemote)
    {
        g_object_unref (pApplication);

        return 0;
    }

    guint nNameOwnership = g_bus_own_name (G_BUS_TYPE_SESSION, INDICATOR_APPLICATION_DBUS_ADDR, G_BUS_NAME_OWNER_FLAGS_NONE, onBusAcquired, onNameAcquired, onNameLost, NULL, NULL);
    pMainLoop = g_main_loop_new (NULL, FALSE);
    g_main_loop_run (pMainLoop);
    g_debug ("Finishing Main Loop");
    g_bus_unown_name (nNameOwnership);
    g_main_loop_unref (pMainLoop);
    g_object_unref (G_OBJECT (pWatcher));
    g_object_unref (G_OBJECT (pAppstore));
    g_object_unref (pApplication);

    return 0;
}
