#include "matriceqr.h"

#include <cstddef>
#include <limits>
#include <stdexcept>

MatriceQr::MatriceQr(int version)
  : m_version{version},
  m_taille{0},
  m_modules{}
{
  if (m_version < 1 || m_version > 40)
  {
    throw std::invalid_argument("La version du QR code doit être comprise entre 1 et 40");
  }

  m_taille = 21 + 4 * (m_version - 1);

  m_modules.assign(static_cast<std::size_t>(m_taille), std::vector<Module>(static_cast<std::size_t>(m_taille)));

  placer_zones_reservees();
}

int MatriceQr::obtenir_version() const
{
  return m_version;
}

int MatriceQr::obtenir_taille() const
{
  return m_taille;
}

bool MatriceQr::coordonnees_valides(int ligne, int colonne) const
{
  return ligne >= 0 && ligne < m_taille && colonne >= 0 && colonne < m_taille;
}

bool MatriceQr::est_noir(int ligne, int colonne) const
{
  if (!coordonnees_valides(ligne, colonne))
  {
    throw std::out_of_range("Coordonnées situées hors de la matrice");
  }

  return m_modules[static_cast<std::size_t>(ligne)][static_cast<std::size_t>(colonne)].noir;
}

bool MatriceQr::est_reserve(int ligne, int colonne) const
{
  if (!coordonnees_valides(ligne, colonne))
  {
    throw std::out_of_range("Coordonnées situées hors de la matrice");
  }

  return m_modules[static_cast<std::size_t>(ligne)][static_cast<std::size_t>(colonne)].reserve;
}

void MatriceQr::definir_module(int ligne, int colonne, bool noir, bool reserve)
{
  if (!coordonnees_valides(ligne, colonne))
  {
    throw std::out_of_range("Impossible de définir un module hors de la matrice");
  }

  Module &module{m_modules[static_cast<std::size_t>(ligne)][static_cast<std::size_t>(colonne)]};

  module.noir = noir;
  module.reserve = reserve;
}

void MatriceQr::placer_zones_reservees()
{
  placer_motifs_positionnement();
  placer_separateurs();
  placer_motifs_synchronisation();
  placer_motifs_alignement();
  reserver_informations_format();
  reserver_informations_version();
  placer_module_sombre();
}

void MatriceQr::placer_motifs_positionnement()
{
  placer_motif_positionnement(0, 0);
  placer_motif_positionnement(0, m_taille - 7);
  placer_motif_positionnement(m_taille - 7, 0);
}

void MatriceQr::placer_motif_positionnement(int ligneDepart, int colonneDepart)
{
  for (int ligne{0}; ligne < 7; ligne++)
  {
    for (int colonne{0}; colonne < 7; colonne++)
    {
      const bool bordure{ligne == 0 || ligne == 6 || colonne == 0 || colonne == 6};

      const bool centre{ligne >= 2 && ligne <= 4 && colonne >= 2 && colonne <= 4};

      definir_module(ligneDepart + ligne, colonneDepart + colonne, bordure || centre, true);
    }
  }
}

void MatriceQr::placer_separateurs()
{
  /*
   * Chaque séparateur forme une bordure blanche
   * autour de son motif de positionnement.
   */
  for (int position{0}; position < 8; position++)
  {
    // Séparateur du motif supérieur gauche.
    definir_module(7, position, false, true);
    definir_module(position, 7, false, true);

    // Séparateur du motif supérieur droit.
    definir_module(7, m_taille - 1 - position, false, true);
    definir_module(position, m_taille - 8, false, true);

    // Séparateur du motif inférieur gauche.
    definir_module(m_taille - 8, position, false, true);
    definir_module(m_taille - 1 - position, 7, false, true);
  }
}

void MatriceQr::placer_motifs_synchronisation()
{
  /*
   * La ligne 6 et la colonne 6 alternent
   * les modules noirs et blancs.
   */
  for (int position{8}; position < m_taille - 8; position++)
  {
    const bool noir{position % 2 == 0};

    definir_module(6, position, noir, true);
    definir_module(position, 6, noir, true);
  }
}

void MatriceQr::placer_motif_alignement(int ligneCentre, int colonneCentre)
{
  for (int ligne{0}; ligne < 5; ligne++)
  {
    for (int colonne{0}; colonne < 5; colonne++)
    {
      const bool bordure{ligne == 0 || ligne == 4 || colonne == 0 || colonne == 4};

      const bool centre{ligne == 2 && colonne == 2};

      definir_module(ligneCentre - 2 + ligne, colonneCentre - 2 + colonne, bordure || centre, true);
    }
  }
}

void MatriceQr::placer_motifs_alignement()
{
  // La version 1 ne contient aucun motif d’alignement.
  if (m_version == 1)
  {
    return;
  }

  /*
   * Nombre de positions d’alignement sur chaque axe.
   * Pour la version 2 : 2 positions, 6 et 18.
   */
  const int nombrePositions{m_version / 7 + 2};

  /*
   * Espacement entre les centres des motifs.
   * La version 32 constitue un cas particulier
   * défini par la norme.
   */
  const int pas{m_version == 32 ? 26 : (m_version * 4 + nombrePositions * 2 + 1) / (nombrePositions * 2 - 2) * 2};

  std::vector<int> positions(static_cast<std::size_t>(nombrePositions));

  positions[0] = 6;

  int position{m_taille - 7};

  for (int indice{nombrePositions - 1}; indice >= 1; indice--)
  {
    positions[static_cast<std::size_t>(indice)] = position;
    position -= pas;
  }

  /*
   * On combine toutes les positions horizontales
   * et verticales, sauf les trois emplacements déjà
   * occupés par les motifs de positionnement.
   */
  for (int indiceLigne{0}; indiceLigne < nombrePositions; indiceLigne++)
  {
    for (int indiceColonne{0}; indiceColonne < nombrePositions; indiceColonne++)
    {
      const bool motifSuperieurGauche{indiceLigne == 0 && indiceColonne == 0};
      const bool motifSuperieurDroit{indiceLigne == 0 && indiceColonne == nombrePositions - 1};
      const bool motifInferieurGauche{indiceLigne == nombrePositions - 1 && indiceColonne == 0};

      if (motifSuperieurGauche || motifSuperieurDroit || motifInferieurGauche)
      {
        continue;
      }

      placer_motif_alignement(positions[static_cast<std::size_t>(indiceLigne)], positions[static_cast<std::size_t>(indiceColonne)]);
    }
  }
}

void MatriceQr::reserver_informations_format()
{
  /*
   * Première copie des 15 modules de format,
   * située autour du motif supérieur gauche.
   */
  for (int position{0}; position <= 5; position++)
  {
    definir_module(8, position, false, true);
    definir_module(position, 8, false, true);
  }

  definir_module(8, 7, false, true);
  definir_module(8, 8, false, true);
  definir_module(7, 8, false, true);

  /*
   * Deuxième copie :
   * 8 modules à droite et 7 modules en bas.
   */
  for (int position{0}; position < 8; position++)
  {
    definir_module(8, m_taille - 1 - position, false, true);
  }

  for (int position{0}; position < 7; position++)
  {
    definir_module(m_taille - 1 - position, 8, false, true);
  }
}

void MatriceQr::reserver_informations_version()
{
  if (m_version < 7)
  {
    return;
  }

  int reste{m_version};

  for (int i{0}; i < 12; ++i)
  {
    reste = (reste << 1) ^ (((reste >> 11) & 1) * 0x1F25);
  }

  const int informationsVersion{(m_version << 12) | reste};

  for (int i{0}; i < 18; ++i)
  {
    const bool noir{((informationsVersion >> i) & 1) != 0};
    const int positionLongue{m_taille - 11 + i % 3};
    const int positionCourte{i / 3};

    definir_module(positionCourte, positionLongue, noir, true);

    definir_module(positionLongue, positionCourte, noir, true);
  }
}

void MatriceQr::placer_module_sombre()
{
  /*
   * Les indices commencent à zéro.
   * Sa ligne est 4 × version + 9 et sa colonne est 8.
   */
  const int ligne{4 * m_version + 9};

  definir_module(ligne, 8, true, true);
}

void MatriceQr::placer_donnees(const std::vector<std::uint8_t> &octets)
{
  /*
   * Conversion des octets en bits.
   *
   * Chaque octet est lu du bit de poids fort
   * vers le bit de poids faible.
   */
  std::vector<std::uint8_t> bits;
  bits.reserve(octets.size() * 8);

  for (std::uint8_t octet : octets)
  {
    for (int position{7}; position >= 0; position--)
    {
      const std::uint8_t bit{static_cast<std::uint8_t>((octet >> position) & 1U)};
      bits.push_back(bit);
    }
  }

  /*
   * Comptage des modules disponibles afin de vérifier
   * que le flux tient dans la matrice.
   */
  std::size_t nombreModulesLibres{0};

  for (int ligne{0}; ligne < m_taille; ligne++)
  {
    for (int colonne{0}; colonne < m_taille; colonne++)
    {
      if (!est_reserve(ligne, colonne))
      {
        nombreModulesLibres++;
      }
    }
  }

  if (bits.size() > nombreModulesLibres)
  {
    throw std::length_error("Le flux de données est trop grand pour la matrice");
  }

  std::size_t indiceBit{0};
  bool remonter{true};

  /*
   * Le parcours commence dans le coin inférieur droit.
   * Il traite deux colonnes à la fois.
   */
  for (int colonneDroite{m_taille - 1}; colonneDroite >= 1; colonneDroite -= 2)
  {
    /*
     * La colonne 6 contient le motif vertical
     * de synchronisation. Il faut la sauter.
     *
     * Après les colonnes 8 et 7, la prochaine
     * paire sera donc 5 et 4.
     */
    if (colonneDroite == 6)
      colonneDroite = 5;

    for (int deplacement{0}; deplacement < m_taille; deplacement++)
    {
      const int ligne{remonter ? m_taille - 1 - deplacement : deplacement};

      /*
       * Dans chaque ligne, on traite d'abord
       * la colonne droite, puis celle de gauche.
       */
      for (int decalageColonne{0}; decalageColonne < 2; decalageColonne++)
      {
        const int colonne{colonneDroite - decalageColonne};

        if (est_reserve(ligne, colonne))
          continue;

        bool noir{false};

        /*
         * Lorsque tous les bits des octets sont placés,
         * les modules restants sont les bits résiduels.
         * Ils sont initialement définis à 0, donc blancs.
         */
        if (indiceBit < bits.size())
        {
          noir = bits[indiceBit] != 0;
          indiceBit++;
        }

        definir_module(ligne, colonne, noir, false);
      }
    }

    remonter = !remonter;
  }

  /*
   * Cette vérification détecte une éventuelle erreur
   * dans l'algorithme de parcours.
   */
  if (indiceBit != bits.size())
  {
    throw std::runtime_error("Tous les bits n'ont pas été placés dans la matrice");
  }
}

/*
Conditions des huit masques
*/
bool MatriceQr::condition_masque(int masque, int ligne, int colonne) const
{
  const int produit{ligne * colonne};

  switch (masque)
  {
  case 0:
    return (ligne + colonne) % 2 == 0;

  case 1:
    return ligne % 2 == 0;

  case 2:
    return colonne % 3 == 0;

  case 3:
    return (ligne + colonne) % 3 == 0;

  case 4:
    return (ligne / 2 + colonne / 3) % 2 == 0;

  case 5:
    return produit % 2 + produit % 3 == 0;

  case 6:
    return (produit % 2 + produit % 3) % 2 == 0;

  case 7:
    return ((ligne + colonne) % 2 + produit % 3) % 2 == 0;

  default:
    throw std::invalid_argument(
      "Le numéro du masque doit être compris entre 0 et 7");
  }
}

//Application d’un masque
void MatriceQr::appliquer_masque(int masque)
{
  if (masque < 0 || masque > 7)
  {
    throw std::invalid_argument("Le numéro du masque doit être compris entre 0 et 7");
  }

  for (int ligne{0}; ligne < m_taille; ligne++)
  {
    for (int colonne{0}; colonne < m_taille; colonne++)
    {
      Module &module{m_modules[static_cast<std::size_t>(ligne)][static_cast<std::size_t>(colonne)]};

      /*
       * Le masque ne doit jamais modifier
       * les zones réservées.
       */
      if (!module.reserve && condition_masque(masque, ligne, colonne))
      {
        module.noir = !module.noir;
      }
    }
  }
}

// Informations de format
void MatriceQr::placer_informations_format(NiveauCorrection niveauCorrection, int masque)
{
  if (masque < 0 || masque > 7)
    throw std::invalid_argument("Le numéro du masque doit être compris entre 0 et 7");

  int bitsNiveau{0};

  /*
   * Valeurs imposées par le format QR :
   *
   * M → 00
   * L → 01
   * H → 10
   * Q → 11
   */
  switch (niveauCorrection)
  {
  case NiveauCorrection::M:
    bitsNiveau = 0b00;
    break;

  case NiveauCorrection::L:
    bitsNiveau = 0b01;
    break;

  case NiveauCorrection::H:
    bitsNiveau = 0b10;
    break;

  case NiveauCorrection::Q:
    bitsNiveau = 0b11;
    break;
  }

  /*
   * Les cinq bits initiaux contiennent :
   *
   * 2 bits pour le niveau de correction
   * 3 bits pour le numéro du masque
   */
  const int donneesFormat{bitsNiveau << 3 | masque};

  /*
   * Calcul des 10 bits de correction BCH
   * avec le polynôme 0x537.
   */
  int reste{donneesFormat};

  for (int indice{0}; indice < 10; indice++)
  {
    reste = (reste << 1) ^ (((reste >> 9) & 1) * 0x537);
  }

  /*
   * Le format QR impose ensuite un XOR
   * avec la valeur 0x5412.
   */
  const int bitsFormat{((donneesFormat << 10) | reste) ^ 0x5412};

  /*
   * Première copie autour du motif supérieur gauche.
   */
  for (int position{0}; position <= 5; position++)
  {
    const bool noir{((bitsFormat >> position) & 1) != 0};
    definir_module(position, 8, noir, true);
  }

  definir_module(7, 8, ((bitsFormat >> 6) & 1) != 0, true);

  definir_module(8, 8, ((bitsFormat >> 7) & 1) != 0, true);

  definir_module(8, 7, ((bitsFormat >> 8) & 1) != 0, true);

  for (int position{9}; position < 15; position++)
  {
    const bool noir{((bitsFormat >> position) & 1) != 0};
    definir_module(8, 14 - position, noir, true);
  }

  /*
   * Deuxième copie :
   * 8 modules à droite et 7 modules en bas.
   */
  for (int position{0}; position < 8; position++)
  {
    const bool noir{((bitsFormat >> position) & 1) != 0};
    definir_module(8, m_taille - 1 - position, noir, true);
  }

  for (int position{8}; position < 15; position++)
  {
    const bool noir{((bitsFormat >> position) & 1) != 0};
    definir_module(m_taille - 15 + position, 8, noir, true);
  }

  /*
   * Le module sombre est rétabli, car il se trouve
   * à proximité des informations de format.
   */
  placer_module_sombre();
}

// Pénalité des longues séquences
int MatriceQr::calculer_penalite_sequences() const
{
  int penalite{0};

  // Séquences horizontales.
  for (int ligne{0}; ligne < m_taille; ligne++)
  {
    bool couleurPrecedente{est_noir(ligne, 0)};
    int longueurSequence{1};

    for (int colonne{1}; colonne < m_taille; colonne++)
    {
      const bool couleur{est_noir(ligne, colonne)};

      if (couleur == couleurPrecedente)
      {
        longueurSequence++;
      }
      else
      {
        if (longueurSequence >= 5)
        {
          penalite += 3 + longueurSequence - 5;
        }

        couleurPrecedente = couleur;
        longueurSequence = 1;
      }
    }

    if (longueurSequence >= 5)
    {
      penalite += 3 + longueurSequence - 5;
    }
  }

  // Séquences verticales.
  for (int colonne{0}; colonne < m_taille; colonne++)
  {
    bool couleurPrecedente{est_noir(0, colonne)};
    int longueurSequence{1};

    for (int ligne{1}; ligne < m_taille; ligne++)
    {
      const bool couleur{est_noir(ligne, colonne)};

      if (couleur == couleurPrecedente)
      {
        longueurSequence++;
      }
      else
      {
        if (longueurSequence >= 5)
          penalite += 3 + longueurSequence - 5;

        couleurPrecedente = couleur;
        longueurSequence = 1;
      }
    }

    if (longueurSequence >= 5)
      penalite += 3 + longueurSequence - 5;
  }

  return penalite;
}

// Pénalité des blocs de 2 × 2
int MatriceQr::calculer_penalite_blocs() const
{
  int penalite{0};

  for (int ligne{0}; ligne < m_taille - 1; ligne++)
  {
    for (int colonne{0}; colonne < m_taille - 1; colonne++)
    {
      const bool couleur{est_noir(ligne, colonne)};
      if (est_noir(ligne, colonne + 1) == couleur && est_noir(ligne + 1, colonne) == couleur && est_noir(ligne + 1, colonne + 1) == couleur)
      {
        penalite += 3;
      }
    }
  }

  return penalite;
}

// Recherche des quatre modules blancs
bool MatriceQr::quatre_modules_blancs_horizontaux(int ligne, int colonneDepart) const
{
  if (colonneDepart < 0 || colonneDepart + 4 > m_taille)
    return false;

  for (int decalage{0}; decalage < 4; decalage++)
  {
    if (est_noir(ligne, colonneDepart + decalage))
      return false;
  }

  return true;
}

bool MatriceQr::quatre_modules_blancs_verticaux(int ligneDepart, int colonne) const
{
  if (ligneDepart < 0 || ligneDepart + 4 > m_taille)
    return false;

  for (int decalage{0}; decalage < 4; decalage++)
    if (est_noir(ligneDepart + decalage, colonne))
      return false;

  return true;
}

//Pénalité des motifs ressemblant aux repères
int MatriceQr::calculer_penalite_motifs() const
{
  int penalite{0};

  for (int ligne{0}; ligne < m_taille; ligne++)
  {
    for (int colonne{0}; colonne + 6 < m_taille; colonne++)
    {
      const bool motif{est_noir(ligne, colonne) && !est_noir(ligne, colonne + 1) && est_noir(ligne, colonne + 2) && est_noir(ligne, colonne + 3) && est_noir(ligne, colonne + 4) && !est_noir(ligne, colonne + 5) && est_noir(ligne, colonne + 6)};

      if (motif && (quatre_modules_blancs_horizontaux(ligne, colonne - 4) || quatre_modules_blancs_horizontaux(ligne, colonne + 7)))
        penalite += 40;
    }
  }

  for (int colonne{0}; colonne < m_taille; colonne++)
  {
    for (int ligne{0}; ligne + 6 < m_taille; ligne++)
    {
      const bool motif{est_noir(ligne, colonne) && !est_noir(ligne + 1, colonne) && est_noir(ligne + 2, colonne) && est_noir(ligne + 3, colonne) && est_noir(ligne + 4, colonne) && !est_noir(ligne + 5, colonne) && est_noir(ligne + 6, colonne)};

      if (motif && (quatre_modules_blancs_verticaux(ligne - 4, colonne) || quatre_modules_blancs_verticaux(ligne + 7, colonne)))
        penalite += 40;
    }
  }

  return penalite;
}

/*
Pénalité de proportion
Chaque écart de 5 % par rapport à 50 % de modules noirs ajoute dix points
*/
int MatriceQr::calculer_penalite_proportion() const
{
  int nombreModulesNoirs{0};

  for (int ligne{0}; ligne < m_taille; ligne++)
  {
    for (int colonne{0}; colonne < m_taille; colonne++)
    {
      if (est_noir(ligne, colonne))
      {
        nombreModulesNoirs++;
      }
    }
  }

  const int nombreModulesTotal{m_taille * m_taille};

  int difference{nombreModulesNoirs * 2 - nombreModulesTotal};

  if (difference < 0)
    difference = -difference;

  const int nombreEcartsCinqPourCent{difference * 10 / nombreModulesTotal};

  return nombreEcartsCinqPourCent * 10;
}

/*
Pénalité totale
*/
int MatriceQr::calculer_penalite() const
{
  return calculer_penalite_sequences() + calculer_penalite_blocs() + calculer_penalite_motifs() + calculer_penalite_proportion();
}

/*
Sélection du meilleur masque
*/
int MatriceQr::choisir_meilleur_masque(NiveauCorrection niveauCorrection)
{
  int meilleurMasque{0};
  int meilleurePenalite{std::numeric_limits<int>::max()};

  for (int masque{0}; masque < 8; masque++)
  {
    /*
     * Application temporaire du masque.
     */
    appliquer_masque(masque);

    /*
     * Les informations de format dépendent
     * du masque actuellement essayé.
     */
    placer_informations_format(niveauCorrection, masque);

    const int penalite{calculer_penalite()};

    if (penalite < meilleurePenalite)
    {
      meilleurePenalite = penalite;
      meilleurMasque = masque;
    }

    /*
     * Une seconde application du même masque
     * restaure les données originales.
     */
    appliquer_masque(masque);
  }

  /*
   * Application définitive du meilleur masque.
   */
  appliquer_masque(meilleurMasque);

  placer_informations_format(niveauCorrection, meilleurMasque);

  return meilleurMasque;
}

