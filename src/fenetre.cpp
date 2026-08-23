#include "fenetre.h"

#include <exception>
#include <string>
#include <vector>

Fenetre::Fenetre()
  : m_generateur{},
  m_zoneQr{},
  m_boitePrincipale{Gtk::Orientation::VERTICAL, 10},
  m_labelTexte{"Texte ou URL à encoder :"},
  m_defilementTexte{},
  m_zoneTexte{},
  m_boiteCommandes{Gtk::Orientation::HORIZONTAL, 10},
  m_labelCorrection{"Correction :"},
  m_listeCorrections{},
  m_menuCorrection{},
  m_boutonGenerer{"Générer"},
  m_boutonEffacer{"Effacer"},
  m_boutonQuitter{"Quitter"},
  m_labelEtat{}
{
  set_title("Générateur de QR code");
  set_default_size(650, 750);

  m_boitePrincipale.set_margin(10);
  set_child(m_boitePrincipale);

  /*
   * Zone de saisie.
   */
  m_labelTexte.set_halign(Gtk::Align::START);
  m_boitePrincipale.append(m_labelTexte);

  m_zoneTexte.set_wrap_mode(Gtk::WrapMode::WORD_CHAR);

  m_defilementTexte.set_policy(Gtk::PolicyType::AUTOMATIC, Gtk::PolicyType::AUTOMATIC);

  m_defilementTexte.set_min_content_height(100);
  m_defilementTexte.set_child(m_zoneTexte);

  m_boitePrincipale.append(m_defilementTexte);

  /*
   * Niveaux de correction disponibles.
   */
  const std::vector<Glib::ustring> corrections{"L", "M", "Q", "H"};

  m_listeCorrections = Gtk::StringList::create(corrections);
  m_menuCorrection.set_model(m_listeCorrections);

  // Le niveau M est sélectionné par défaut.
  m_menuCorrection.set_selected(1);

  /*
   * Ligne des commandes.
   */
  m_boiteCommandes.set_halign(Gtk::Align::CENTER);

  m_boiteCommandes.append(m_labelCorrection);
  m_boiteCommandes.append(m_menuCorrection);
  m_boiteCommandes.append(m_boutonGenerer);
  m_boiteCommandes.append(m_boutonEffacer);
  m_boiteCommandes.append(m_boutonQuitter);

  m_boitePrincipale.append(m_boiteCommandes);

  /*
   * Zone d'affichage du QR code.
   */
  m_boitePrincipale.append(m_zoneQr);

  /*
   * Message d'état.
   */
  m_labelEtat.set_halign(Gtk::Align::START);
  m_labelEtat.set_wrap(true);

  m_boitePrincipale.append(m_labelEtat);

  /*
   * Connexion des boutons.
   */
  m_boutonGenerer.signal_clicked().connect([this]() {generer_qr(); });
  m_boutonEffacer.signal_clicked().connect([this]() {effacer(); });
  m_boutonQuitter.signal_clicked().connect([this]() {quitter(); });

  /*
   * Texte temporaire permettant de tester immédiatement
   * la génération et la lecture avec un téléphone.
   */
  m_zoneTexte.get_buffer()->set_text("https://duckduckgo.com/");
}

NiveauCorrection Fenetre::obtenir_niveau_correction() const
{
  switch (m_menuCorrection.get_selected())
  {
  case 0:
    return NiveauCorrection::L;

  case 1:
    return NiveauCorrection::M;

  case 2:
    return NiveauCorrection::Q;

  case 3:
    return NiveauCorrection::H;

  default:
    return NiveauCorrection::M;
  }
}

void Fenetre::generer_qr()
{
  const Glib::ustring texteGlib{m_zoneTexte.get_buffer()->get_text()};

  const std::string texte{texteGlib.raw()};

  if (texte.empty())
  {
    m_zoneQr.effacer();
    m_labelEtat.set_text("Le texte à encoder est vide.");

    return;
  }

  try
  {
    const NiveauCorrection niveauCorrection{obtenir_niveau_correction()};
    const MatriceQr matrice{m_generateur.generer(texte, niveauCorrection)};

    m_zoneQr.set_matrice(matrice);

    m_labelEtat.set_text("QR code généré : version " + std::to_string(matrice.obtenir_version()) + ".");
  }
  catch (const std::exception &erreur)
  {
    m_zoneQr.effacer();

    m_labelEtat.set_text(
      std::string{"Erreur : "} +
      erreur.what());
  }
}

void Fenetre::effacer()
{
  m_zoneTexte.get_buffer()->set_text("");
  m_zoneQr.effacer();
  m_labelEtat.set_text("");
}

void Fenetre::quitter()
{
  hide();
}
