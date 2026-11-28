#ifndef __APPLICATION_SERVICE_APPSTORE_H__
#define __APPLICATION_SERVICE_APPSTORE_H__

#include <gio/gio.h>

G_BEGIN_DECLS

#define APPLICATION_SERVICE_APPSTORE_TYPE (application_service_appstore_get_type ())
#define APPLICATION_SERVICE_APPSTORE(pObject) (G_TYPE_CHECK_INSTANCE_CAST ((pObject), APPLICATION_SERVICE_APPSTORE_TYPE, ApplicationServiceAppstore))
#define IS_APPLICATION_SERVICE_APPSTORE(pObject) (G_TYPE_CHECK_INSTANCE_TYPE ((pObject), APPLICATION_SERVICE_APPSTORE_TYPE))

typedef struct
{
    GCancellable *pBusCancel;
    GDBusConnection *pBus;
    guint nDbusRegistration;
    GList *lApplications;
    GSettings *pSettings;
} ApplicationServiceAppstorePrivate;

typedef struct
{
    GObject parent;
    ApplicationServiceAppstorePrivate *pPrivate;
} ApplicationServiceAppstore;

typedef struct
{
    GObjectClass parent_class;
    void (*onApplicationAdded) (ApplicationServiceAppstore *pAppstore, gchar *, gint, gchar *, gchar *, gpointer);
    void (*onApplicationRemoved) (ApplicationServiceAppstore *pAppstore, gint, gpointer);
    void (*onApplicationIconChanged)(ApplicationServiceAppstore *pAppstore, gint, const gchar *, gpointer);
    void (*onApplicationIconThemePathChanged)(ApplicationServiceAppstore *pAppstore, gint, const gchar *, gpointer);
    void (*onApplicationLabelChanged)(ApplicationServiceAppstore *pAppstore, gint, const gchar *, const gchar *, gpointer);
} ApplicationServiceAppstoreClass;

ApplicationServiceAppstore* application_service_appstore_new (void);
GType application_service_appstore_get_type (void);
void  applicationServiceAppstoreApplicationAdd (ApplicationServiceAppstore * pAppstore, const gchar *sDbusName, const gchar *sDbusObject);
gchar** applicationServiceAppstoreApplicationGetList (ApplicationServiceAppstore *pAppstore);

G_END_DECLS

#endif
