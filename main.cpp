#include <gtkmm/application.h>
#include "fenetre.h"

int main(int argc, char *argv[])
{
  auto application{Gtk::Application::create("org.example.generateur_qr")};

  return application->make_window_and_run<Fenetre>(argc, argv);
}
