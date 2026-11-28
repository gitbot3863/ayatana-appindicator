#ifndef __APPLICATION_SERVICE_WATCHER_H__
#define __APPLICATION_SERVICE_WATCHER_H__

#include <gio/gio.h>
#include "application-service-appstore.h"

G_BEGIN_DECLS

#define APPLICATION_SERVICE_WATCHER_TYPE (application_service_watcher_get_type ())
#define APPLICATION_SERVICE_WATCHER(pObject) (G_TYPE_CHECK_INSTANCE_CAST ((pObject), APPLICATION_SERVICE_WATCHER_TYPE, ApplicationServiceWatcher))
#define IS_APPLICATION_SERVICE_WATCHER(pObject) (G_TYPE_CHECK_INSTANCE_TYPE ((pObject), APPLICATION_SERVICE_WATCHER_TYPE))

typedef struct {
    ApplicationServiceAppstore *pAppstore;
    GDBusConnection *pConnection;
    guint nDbusRegistration;
    guint nNameOwnership;
} ApplicationServiceWatcherPrivate;

typedef struct
{
    GObject parent;
    ApplicationServiceWatcherPrivate *pPrivate;
} ApplicationServiceWatcher;

typedef struct
{
    GObjectClass parent_class;
    void (*status_notifier_item_registered) (ApplicationServiceWatcher *pWatcher, gchar *pObject, gpointer pData);
    void (*status_notifier_item_unregistered) (ApplicationServiceWatcher *pWatcher, gchar *pObject, gpointer pData);
    void (*status_notifier_host_registered) (ApplicationServiceWatcher *pWatcher, gpointer pData);
} ApplicationServiceWatcherClass;

GType application_service_watcher_get_type (void);
ApplicationServiceWatcher* application_service_watcher_new (ApplicationServiceAppstore *pAppstore);

G_END_DECLS

#endif
