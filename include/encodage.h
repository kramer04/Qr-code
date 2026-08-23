#ifndef ENCODAGE_H
#define ENCODAGE_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

class Encodage
{
public:
  std::size_t calculer_nombre_bits(const std::string &texte, int version) const;
  std::vector<std::uint8_t> encoder_octets(const std::string &texte, int version, std::size_t capaciteOctets) const;

private:
  int obtenir_nombre_bits_longueur(int version) const;
  bool necessite_eci(const std::string &texte) const;

  void ajouter_bits(std::vector<std::uint8_t> &bits, std::uint32_t valeur, int nombreBits) const;
  std::vector<std::uint8_t> convertir_en_octets(const std::vector<std::uint8_t> &bits) const;
};

#endif
