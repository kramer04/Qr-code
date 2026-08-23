#ifndef MATRICEQR_H
#define MATRICEQR_H

#include <cstdint>
#include <vector>

enum class NiveauCorrection
{
  L, M, Q, H
};

class MatriceQr
{
public:
  explicit MatriceQr(int version);

  int obtenir_version() const;
  int obtenir_taille() const;

  bool est_noir(int ligne, int colonne) const;
  bool est_reserve(int ligne, int colonne) const;

  void placer_donnees(const std::vector<std::uint8_t> &octets);
  int choisir_meilleur_masque(NiveauCorrection niveauCorrection);

private:
  struct Module
  {
    bool noir{false};
    bool reserve{false};
  };

  int m_version;
  int m_taille;

  std::vector<std::vector<Module>> m_modules;

  bool coordonnees_valides(int ligne, int colonne) const;
  void definir_module(int ligne, int colonne, bool noir, bool reserve);

  void placer_zones_reservees();
  void placer_motifs_positionnement();
  void placer_motif_positionnement(int ligneDepart, int colonneDepart);
  void placer_separateurs();
  void placer_motifs_synchronisation();
  void placer_motifs_alignement();
  void placer_motif_alignement(int ligneCentre, int colonneCentre);
  void reserver_informations_format();
  void reserver_informations_version();
  void placer_module_sombre();

  bool condition_masque(int masque, int ligne, int colonne) const;
  void appliquer_masque(int masque);
  void placer_informations_format(NiveauCorrection niveauCorrection, int masque);

  int calculer_penalite() const;
  int calculer_penalite_sequences() const;
  int calculer_penalite_blocs() const;
  int calculer_penalite_motifs() const;
  int calculer_penalite_proportion() const;

  bool quatre_modules_blancs_horizontaux(int ligne, int colonneDepart) const;
  bool quatre_modules_blancs_verticaux(int ligneDepart, int colonne) const;
};

#endif
