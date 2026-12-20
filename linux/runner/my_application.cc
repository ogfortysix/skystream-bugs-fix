
#include "my_application.h"

#include <flutter_linux/flutter_linux.h>

#ifdef GDK_WINDOWING_X11
#include <gdk/gdkx.h>
#endif

#include "flutter/generated_plugin_registrant.h"

struct _MyApplication {
  GtkApplication parent_instance;
  char** dart_entrypoint_arguments;
};

G_DEFINE_TYPE(MyApplication, my_application, GTK_TYPE_APPLICATION)

// Called when first Flutter frame received.
static void first_frame_cb(MyApplication* self, FlView* view) {
  gtk_widget_show(gtk_widget_get_toplevel(GTK_WIDGET(view)));
}

// Implements GApplication::activate.
static void my_application_activate(GApplication* application) {
  MyApplication* self = MY_APPLICATION(application);

  GtkWindow* window =
      GTK_WINDOW(gtk_application_window_new(GTK_APPLICATION(application)));

  // Configure the window title.
  gboolean use_header_bar = TRUE;

#ifdef GDK_WINDOWING_X11
  GdkScreen* wm_screen = gtk_window_get_screen(window);

  if (GDK_IS_X11_SCREEN(wm_screen)) {
    const gchar* wm_name =
        gdk_x11_screen_get_window_manager_name(wm_screen);

    if (g_strcmp0(wm_name, "GNOME Shell") != 0) {
      use_header_bar = FALSE;
    }
  }
#endif

  if (use_header_bar) {
    GtkHeaderBar* header_bar = GTK_HEADER_BAR(gtk_header_bar_new());

    gtk_widget_show(GTK_WIDGET(header_bar));
    gtk_header_bar_set_title(header_bar, "CloudStreamX");
    gtk_header_bar_set_show_close_button(header_bar, TRUE);

    gtk_window_set_titlebar(window, GTK_WIDGET(header_bar));
  } else {
    gtk_window_set_title(window, "CloudStreamX");
  }

  // Get the available screen area.
  GdkScreen* screen = gtk_window_get_screen(window);

  int monitor = gdk_screen_get_primary_monitor(screen);

  GdkRectangle work_area;
  gdk_screen_get_monitor_workarea(screen, monitor, &work_area);

  int screen_width = work_area.width;
  int screen_height = work_area.height;

  // Calculate window size using 75% of available screen space.
  int window_width = static_cast<int>(screen_width * 0.75);
  int window_height = static_cast<int>(screen_height * 0.75);

  // Apply minimum dimensions without exceeding screen size.
  window_width = MIN(screen_width, MAX(window_width, 800));
  window_height = MIN(screen_height, MAX(window_height, 450));

  // Center the window.
  gtk_window_set_position(window, GTK_WIN_POS_CENTER);

  // Set initial window size.
  gtk_window_set_default_size(window, window_width, window_height);

  // Set minimum window dimensions.
  gtk_widget_set_size_request(
      GTK_WIDGET(window),
      MIN(800, screen_width),
      MIN(450, screen_height));

  g_autoptr(FlDartProject) project = fl_dart_project_new();

  fl_dart_project_set_dart_entrypoint_arguments(
      project, self->dart_entrypoint_arguments);

  FlView* view = fl_view_new(project);

  GdkRGBA background_color;
  gdk_rgba_parse(&background_color, "#000000");

  fl_view_set_background_color(view, &background_color);

  gtk_widget_show(GTK_WIDGET(view));

  GtkWidget* overlay = gtk_overlay_new();

  gtk_widget_show(overlay);

  gtk_container_add(GTK_CONTAINER(overlay), GTK_WIDGET(view));
  gtk_container_add(GTK_CONTAINER(window), overlay);

  // Show the window when Flutter renders.
  g_signal_connect_swapped(
      view,
      "first-frame",
      G_CALLBACK(first_frame_cb),
      self);

  gtk_widget_realize(GTK_WIDGET(view));

  fl_register_plugins(FL_PLUGIN_REGISTRY(view));

  gtk_widget_grab_focus(GTK_WIDGET(view));
}

// Implements GApplication::local_command_line.
static gboolean my_application_local_command_line(
    GApplication* application,
    gchar*** arguments,
    int* exit_status) {

  MyApplication* self = MY_APPLICATION(application);

  self->dart_entrypoint_arguments = g_strdupv(*arguments + 1);

  g_autoptr(GError) error = nullptr;

  if (!g_application_register(application, nullptr, &error)) {
    g_warning("Failed to register: %s", error->message);
    *exit_status = 1;
    return TRUE;
  }

  g_application_activate(application);

  *exit_status = 0;

  return TRUE;
}

// Implements GApplication::startup.
static void my_application_startup(GApplication* application) {
  G_APPLICATION_CLASS(my_application_parent_class)->startup(application);
}

// Implements GApplication::shutdown.
static void my_application_shutdown(GApplication* application) {
  G_APPLICATION_CLASS(my_application_parent_class)->shutdown(application);
}

// Implements GObject::dispose.
static void my_application_dispose(GObject* object) {
  MyApplication* self = MY_APPLICATION(object);

  g_clear_pointer(&self->dart_entrypoint_arguments, g_strfreev);

  G_OBJECT_CLASS(my_application_parent_class)->dispose(object);
}

static void my_application_class_init(MyApplicationClass* klass) {
  G_APPLICATION_CLASS(klass)->activate = my_application_activate;

  G_APPLICATION_CLASS(klass)->local_command_line =
      my_application_local_command_line;

  G_APPLICATION_CLASS(klass)->startup = my_application_startup;
  G_APPLICATION_CLASS(klass)->shutdown = my_application_shutdown;

  G_OBJECT_CLASS(klass)->dispose = my_application_dispose;
}

static void my_application_init(MyApplication* self) {}

MyApplication* my_application_new() {
  g_set_prgname(APPLICATION_ID);

  return MY_APPLICATION(g_object_new(
      my_application_get_type(),
      "application-id", APPLICATION_ID,
      "flags", G_APPLICATION_NON_UNIQUE,
      nullptr));
}

