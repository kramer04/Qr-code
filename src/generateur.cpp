#include "generateurqr.h"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <vector>

namespace
{

  constexpr int OCTETS_CORRECTION_PAR_BLOC[4][41]{
    {
      -1, 7, 10, 15, 20, 26, 18, 20, 24, 30, 18,
      20, 24, 26, 30, 22, 24, 28, 30, 28, 28,
      28, 28, 30, 30, 26, 28, 30, 30, 30, 30,
      30, 30, 30, 30, 30, 30, 30, 30, 30, 30
    },
  {
    -1, 10, 16, 26, 18, 24, 16, 18, 22, 22, 26,
    30, 22, 22, 24, 24, 28, 28, 26, 26, 26,
    26, 28, 28, 28, 28, 28, 28, 28, 28, 28,
    28, 28, 28, 28, 28, 28, 28, 28, 28, 28
  },
  {
    -1, 13, 22, 18, 26, 18, 24, 18, 22, 20, 24,
    28, 26, 24, 20, 30, 24, 28, 28, 26, 30,
    28, 30, 30, 30, 30, 28, 30, 30, 30, 30,
    30, 30, 30, 30, 30, 30, 30, 30, 30, 30
  },
  {
    -1, 17, 28, 22, 16, 22, 28, 26, 26, 24, 28,
    24, 28, 22, 24, 24, 30, 28, 28, 26, 28,
    30, 24, 30, 30, 30, 30, 30, 30, 30, 30,
    30, 30, 30, 30, 30, 30, 30, 30, 30, 30
  }
  };

  constexpr int NOMBRE_BLOCS_CORRECTION[4][41]{
    {
      -1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 4,
      4, 4, 4, 4, 6, 6, 6, 6, 7, 8,
      8, 9, 9, 10, 12, 12, 12, 13, 14, 15,
      16, 17, 18, 19, 19, 20, 21, 22, 24, 25
    },
  {
    -1, 1, 1, 1, 2, 2, 4, 4, 4, 5, 5,
    5, 8, 9, 9, 10, 10, 11, 13, 14, 16,
    17, 17, 18, 20, 21, 23, 25, 26, 28, 29,
    31, 33, 35, 37, 38, 40, 43, 45, 47, 49
  },
  {
    -1, 1, 1, 2, 2, 4, 4, 6, 6, 8, 8,
    8, 10, 12, 16, 12, 17, 16, 18, 21, 20,
    23, 23, 25, 27, 29, 34, 34, 35, 38, 40,
    43, 45, 48, 51, 53, 56, 59, 62, 65, 68
  },
  {
    -1, 1, 1, 2, 4, 4, 4, 5, 6, 8, 8,
    11, 11, 16, 16, 18, 16, 19, 21, 25, 25,
    25, 34, 30, 32, 35, 37, 40, 42, 45, 48,
    51, 54, 57, 60, 63, 66, 70, 74, 77, 81
  }
  };

}

MatriceQr GenerateurQr::generer(const std::string &texte, NiveauCorrection niveauCorrection) const
{
  if (texte.empty())
  {
    throw std::invalid_argument("Le texte à encoder est vide.");
  }

  const int version{choisir_version(texte, niveauCorrection)};
  const std::size_t capaciteDonnees{obtenir_capacite_donnees(version, niveauCorrection)};
  const std::vector<std::uint8_t> octetsDonnees{m_encodage.encoder_octets(texte, version, capaciteDonnees)};
  const std::vector<std::uint8_t> fluxFinal{creer_flux_final(octetsDonnees, version, niveauCorrection)};

  MatriceQr matrice(version);

  matrice.placer_donnees(fluxFinal);
  matrice.choisir_meilleur_masque(niveauCorrection);

  return matrice;
}

int GenerateurQr::choisir_version(const std::string &texte, NiveauCorrection niveauCorrection) const
{
  for (int version{1}; version <= 40; ++version)
  {
    const std::size_t nombreBits{m_encodage.calculer_nombre_bits(texte, version)};
    const std::size_t capaciteBits{obtenir_capacite_donnees(version, niveauCorrection) * 8};

    if (nombreBits != std::numeric_limits<std::size_t>::max() && nombreBits <= capaciteBits)
    {
      return version;
    }
  }

  throw std::length_error("Le texte est trop long, même pour un QR code de version 40.");
}

int GenerateurQr::obtenir_indice_niveau(NiveauCorrection niveauCorrection) const
{
  switch (niveauCorrection)
  {
  case NiveauCorrection::L:
    return 0;

  case NiveauCorrection::M:
    return 1;

  case NiveauCorrection::Q:
    return 2;

  case NiveauCorrection::H:
    return 3;
  }

  throw std::invalid_argument("Niveau de correction inconnu.");
}

std::size_t GenerateurQr::obtenir_nombre_modules_donnees(int version) const
{
  if (version < 1 || version > 40)
  {
    throw std::invalid_argument("La version doit être comprise entre 1 et 40.");
  }

  int nombreModules{(16 * version + 128) * version + 64};

  if (version >= 2)
  {
    const int nombreAlignements{version / 7 + 2};

    nombreModules -= (25 * nombreAlignements - 10) * nombreAlignements - 55;

    if (version >= 7)
    {
      nombreModules -= 36;
    }
  }

  return static_cast<std::size_t>(nombreModules);
}

std::size_t GenerateurQr::obtenir_nombre_octets_bruts(int version) const
{
  return obtenir_nombre_modules_donnees(version) / 8;
}

std::size_t GenerateurQr::obtenir_capacite_donnees(int version, NiveauCorrection niveauCorrection) const
{
  const int nombreBlocs{obtenir_nombre_blocs(version, niveauCorrection)};
  const int octetsCorrectionParBloc{obtenir_nombre_octets_correction_par_bloc(version, niveauCorrection)};
  const std::size_t nombreOctetsBruts{obtenir_nombre_octets_bruts(version)};
  const std::size_t nombreTotalOctetsCorrection{static_cast<std::size_t>(nombreBlocs * octetsCorrectionParBloc)};

  return nombreOctetsBruts - nombreTotalOctetsCorrection;
}

int GenerateurQr::obtenir_nombre_blocs(int version, NiveauCorrection niveauCorrection) const
{
  if (version < 1 || version > 40)
  {
    throw std::invalid_argument("La version doit être comprise entre 1 et 40.");
  }

  const int indiceNiveau{obtenir_indice_niveau(niveauCorrection)};

  return NOMBRE_BLOCS_CORRECTION[indiceNiveau][version];
}

int GenerateurQr::obtenir_nombre_octets_correction_par_bloc(int version, NiveauCorrection niveauCorrection) const
{
  if (version < 1 || version > 40)
  {
    throw std::invalid_argument("La version doit être comprise entre 1 et 40.");
  }

  const int indiceNiveau{obtenir_indice_niveau(niveauCorrection)};

  return OCTETS_CORRECTION_PAR_BLOC[indiceNiveau][version];
}

std::vector<std::uint8_t> GenerateurQr::creer_flux_final(const std::vector<std::uint8_t> &octetsDonnees, int version, NiveauCorrection niveauCorrection) const
{
  const int nombreBlocs{obtenir_nombre_blocs(version, niveauCorrection)};

  const int octetsCorrectionParBloc{
    obtenir_nombre_octets_correction_par_bloc(version, niveauCorrection)};

  const std::size_t nombreOctetsBruts{obtenir_nombre_octets_bruts(version)};

  if (octetsDonnees.size() != obtenir_capacite_donnees(version, niveauCorrection))
  {
    throw std::invalid_argument("Le nombre d'octets de données est incorrect.");
  }

  const int nombreBlocsCourts{nombreBlocs - static_cast<int>(nombreOctetsBruts % nombreBlocs)};
  const int longueurBlocCourt{static_cast<int>(nombreOctetsBruts / nombreBlocs)};
  const int donneesParBlocCourt{longueurBlocCourt - octetsCorrectionParBloc};

  std::vector<std::vector<std::uint8_t>> blocsDonnees;
  std::vector<std::vector<std::uint8_t>> blocsCorrection;

  blocsDonnees.reserve(static_cast<std::size_t>(nombreBlocs));
  blocsCorrection.reserve(static_cast<std::size_t>(nombreBlocs));

  std::size_t positionDonnees{0};

  for (int numeroBloc{0}; numeroBloc < nombreBlocs; ++numeroBloc)
  {
    const int nombreDonneesBloc{donneesParBlocCourt + (numeroBloc < nombreBlocsCourts ? 0 : 1)};

    const auto debutBloc{octetsDonnees.begin() + static_cast<std::ptrdiff_t>(positionDonnees)};

    const auto finBloc{debutBloc + nombreDonneesBloc};

    std::vector<std::uint8_t> blocDonnees{debutBloc, finBloc};

    positionDonnees += blocDonnees.size();

    std::vector<std::uint8_t> blocCorrection{m_reedSolomon.calculer_correction(blocDonnees, static_cast<std::size_t>(octetsCorrectionParBloc))};

    blocsDonnees.push_back(std::move(blocDonnees));
    blocsCorrection.push_back(std::move(blocCorrection));
  }

  if (positionDonnees != octetsDonnees.size())
  {
    throw std::logic_error("La répartition des données dans les blocs a échoué.");
  }

  std::vector<std::uint8_t> fluxFinal;

  fluxFinal.reserve(nombreOctetsBruts);

  std::size_t tailleMaximaleDonnees{0};

  for (const std::vector<std::uint8_t> &bloc : blocsDonnees)
  {
    tailleMaximaleDonnees = std::max(tailleMaximaleDonnees, bloc.size());
  }

  // Entrelacement des octets de données.
  for (std::size_t position{0}; position < tailleMaximaleDonnees; ++position)
  {
    for (const std::vector<std::uint8_t> &bloc : blocsDonnees)
    {
      if (position < bloc.size())
      {
        fluxFinal.push_back(bloc[position]);
      }
    }
  }

  // Entrelacement des octets de correction.
  for (std::size_t position{0}; position < static_cast<std::size_t>(octetsCorrectionParBloc); ++position)
  {
    for (const std::vector<std::uint8_t> &bloc : blocsCorrection)
    {
      fluxFinal.push_back(bloc[position]);
    }
  }

  if (fluxFinal.size() != nombreOctetsBruts)
  {
    throw std::logic_error("La taille du flux final du QR code est incorrecte.");
  }

  return fluxFinal;
}
