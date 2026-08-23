#ifndef GENERATEURQR_H
#define GENERATEURQR_H

#include "encodage.h"
#include "matriceqr.h"
#include "reedsolomon.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

class GenerateurQr
{
public:
  MatriceQr generer(const std::string &texte, NiveauCorrection niveauCorrection) const;

private:
  int choisir_version(const std::string &texte, NiveauCorrection niveauCorrection) const;
  int obtenir_indice_niveau(NiveauCorrection niveauCorrection) const;

  std::size_t obtenir_nombre_modules_donnees(int version) const;
  std::size_t obtenir_nombre_octets_bruts(int version) const;
  std::size_t obtenir_capacite_donnees(int version, NiveauCorrection niveauCorrection) const;

  int obtenir_nombre_blocs(int version, NiveauCorrection niveauCorrection) const;
  int obtenir_nombre_octets_correction_par_bloc(int version, NiveauCorrection niveauCorrection) const;

  std::vector<std::uint8_t> creer_flux_final(
    const std::vector<std::uint8_t> &octetsDonnees,
    int version,
    NiveauCorrection niveauCorrection) const;

  Encodage m_encodage;
  ReedSolomon m_reedSolomon;
};

#endif
