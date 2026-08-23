#ifndef FENETRE_H
#define FENETRE_H

#include <glibmm/refptr.h>
#include <gtkmm/applicationwindow.h>
#include <gtkmm/box.h>
#include <gtkmm/button.h>
#include <gtkmm/dropdown.h>
#include <gtkmm/label.h>
#include <gtkmm/scrolledwindow.h>
#include <gtkmm/stringlist.h>
#include <gtkmm/textview.h>

#include "generateurqr.h"
#include "zoneqr.h"

class Fenetre : public Gtk::ApplicationWindow
{
public:
  Fenetre();

private:
  GenerateurQr m_generateur;
  ZoneQr m_zoneQr;

  Gtk::Box m_boitePrincipale;
  Gtk::Label m_labelTexte;
  Gtk::ScrolledWindow m_defilementTexte;
  Gtk::TextView m_zoneTexte;

  Gtk::Box m_boiteCommandes;
  Gtk::Label m_labelCorrection;
  Glib::RefPtr<Gtk::StringList> m_listeCorrections;
  Gtk::DropDown m_menuCorrection;

  Gtk::Button m_boutonGenerer, m_boutonEffacer, m_boutonQuitter;

  Gtk::Label m_labelEtat;

  void generer_qr();
  void effacer();
  void quitter();
  NiveauCorrection obtenir_niveau_correction() const;
};

#endif
