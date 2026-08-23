#include "zoneqr.h"

#include <algorithm>

ZoneQr::ZoneQr()
  : m_matrice{}
{
  /*
   * Dimensions préférées de la zone de dessin.
   * Elle pourra néanmoins s'agrandir avec la fenêtre.
   */
  set_content_width(450);
  set_content_height(450);

  set_hexpand(true);
  set_vexpand(true);

  /*
   * Fonction appelée par GTK chaque fois que
   * la zone doit être redessinée.
   */
  set_draw_func([this](const Cairo::RefPtr<Cairo::Context> &contexte, int largeur, int hauteur) {dessiner(contexte, largeur, hauteur); });
}

void ZoneQr::set_matrice(const MatriceQr &matrice)
{
  m_matrice = matrice;

  /*
   * Demande à GTK de rappeler la fonction dessiner().
   */
  queue_draw();
}

void ZoneQr::effacer()
{
  m_matrice.reset();
  queue_draw();
}

void ZoneQr::dessiner(const Cairo::RefPtr<Cairo::Context> &contexte, int largeur, int hauteur)
{
  /*
   * Le fond doit rester blanc, quelle que soit
   * la couleur du thème GTK.
   */
  contexte->set_source_rgb(1.0, 1.0, 1.0);
  contexte->paint();

  if (!m_matrice.has_value())
  {
    return;
  }

  constexpr int margeSilencieuse{4};

  const int tailleMatrice{m_matrice->obtenir_taille()};

  /*
   * Quatre modules blancs sont ajoutés de chaque côté.
   */
  const int nombreModulesTotal{tailleMatrice + 2 * margeSilencieuse};

  /*
   * La taille d'un module est volontairement entière.
   * Cela évite des modules partiellement placés entre
   * deux pixels et conserve des contours nets.
   */
  const int tailleModule{std::min(largeur, hauteur) / nombreModulesTotal};

  /*
   * Si la zone est trop petite pour représenter
   * au moins un pixel par module.
   */
  if (tailleModule <= 0)
  {
    return;
  }

  const int tailleQr{nombreModulesTotal * tailleModule};

  const int departX{(largeur - tailleQr) / 2};

  const int departY{(hauteur - tailleQr) / 2};

  /*
   * Les modules noirs sont ajoutés au chemin Cairo,
   * puis remplis en une seule opération.
   */
  contexte->set_source_rgb(0.0, 0.0, 0.0);

  for (int ligne{0}; ligne < tailleMatrice; ligne++)
  {
    for (int colonne{0}; colonne < tailleMatrice; colonne++)
    {
      if (!m_matrice->est_noir(ligne, colonne))
      {
        continue;
      }

      const int positionX{departX + (colonne + margeSilencieuse) * tailleModule};
      const int positionY{departY + (ligne + margeSilencieuse) * tailleModule};

      contexte->rectangle(positionX, positionY, tailleModule, tailleModule);
    }
  }

  contexte->fill();
}
