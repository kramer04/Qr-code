#ifndef ZONEQR_H
#define ZONEQR_H

#include <optional>

#include <cairomm/context.h>
#include <gtkmm/drawingarea.h>

#include "matriceqr.h"

class ZoneQr : public Gtk::DrawingArea
{
public:
  ZoneQr();

  void set_matrice(const MatriceQr &matrice);
  void effacer();

private:
  /*
  L’utilisation de :

  std::optional<MatriceQr>

  permet de représenter les deux états possibles :

  aucun QR code généré
  ou
  une matrice prête à être dessinée
  */
  std::optional<MatriceQr> m_matrice;

  void dessiner(const Cairo::RefPtr<Cairo::Context> &contexte, int largeur, int hauteur);
};

#endif
