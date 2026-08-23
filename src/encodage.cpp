#include "encodage.h"

#include <algorithm>
#include <limits>
#include <stdexcept>

int Encodage::obtenir_nombre_bits_longueur(int version) const
{
  if (version < 1 || version > 40)
  {
    throw std::invalid_argument("La version du QR code doit être comprise entre 1 et 40");
  }

  if (version <= 9)
  {
    return 8;
  }

  return 16;
}

bool Encodage::necessite_eci(const std::string &texte) const
{
  /*
   * Les caractères ASCII utilisent des octets compris
   * entre 0 et 127.
   *
   * La présence d'un octet supérieur ou égal à 128
   * indique un texte UTF-8 non ASCII.
   */
  for (unsigned char caractere : texte)
  {
    if (caractere >= 128)
    {
      return true;
    }
  }

  return false;
}

std::size_t Encodage::calculer_nombre_bits(const std::string &texte, int version) const
{
  const int nombreBitsLongueur{obtenir_nombre_bits_longueur(version)};
  const std::size_t longueurMaximale{static_cast<std::size_t>(nombreBitsLongueur == 8 ? 255 : 65535)};

  /*
   * Une version utilisant un champ de longueur sur
   * 8 bits ne peut pas représenter plus de 255 octets.
   *
   * La valeur maximale de size_t indique ici que
   * le texte est incompatible avec cette version.
   */
  if (texte.size() > longueurMaximale)
  {
    return std::numeric_limits<std::size_t>::max();
  }

  std::size_t nombreBits{0};

  /*
   * Si le texte contient des caractères non ASCII :
   *
   * 4 bits : mode ECI 0111
   * 8 bits : identifiant UTF-8 26
   */
  if (necessite_eci(texte))
  {
    nombreBits += 4 + 8;
  }

  /*
   * Segment en mode octet :
   *
   * 4 bits pour le mode 0100
   * 8 ou 16 bits pour la longueur
   * 8 bits pour chaque octet du texte
   */
  nombreBits += 4;
  nombreBits += static_cast<std::size_t>(nombreBitsLongueur);
  nombreBits += texte.size() * 8;

  return nombreBits;
}

void Encodage::ajouter_bits(std::vector<std::uint8_t> &bits, std::uint32_t valeur, int nombreBits) const
{
  if (nombreBits < 0 || nombreBits > 32)
  {
    throw std::invalid_argument("Le nombre de bits doit être compris entre 0 et 32");
  }

  for (int position{nombreBits - 1}; position >= 0; position--)
  {
    const std::uint8_t bit{static_cast<std::uint8_t>((valeur >> position) & 1U)};
    bits.push_back(bit);
  }
}

std::vector<std::uint8_t> Encodage::convertir_en_octets(const std::vector<std::uint8_t> &bits) const
{
  if (bits.size() % 8 != 0)
  {
    throw std::invalid_argument("Le nombre de bits n'est pas un multiple de 8");
  }

  std::vector<std::uint8_t> octets;
  octets.reserve(bits.size() / 8);

  for (std::size_t position{0}; position < bits.size(); position += 8)
  {
    std::uint8_t octet{0};

    for (std::size_t indice{0}; indice < 8; indice++)
    {
      octet = static_cast<std::uint8_t>((octet << 1) | bits[position + indice]);
    }

    octets.push_back(octet);
  }

  return octets;
}

std::vector<std::uint8_t> Encodage::encoder_octets(const std::string &texte, int version, std::size_t capaciteOctets) const
{
  const int nombreBitsLongueur{obtenir_nombre_bits_longueur(version)};
  const std::size_t nombreBitsNecessaires{calculer_nombre_bits(texte, version)};

  if (nombreBitsNecessaires == std::numeric_limits<std::size_t>::max())
  {
    throw std::length_error("Le texte ne peut pas être représenté par le champ de longueur de cette version");
  }

  const std::size_t capaciteBits{capaciteOctets * 8};

  if (nombreBitsNecessaires > capaciteBits)
  {
    throw std::length_error("Le texte ne tient pas dans la version demandée");
  }

  std::vector<std::uint8_t> bits;
  bits.reserve(capaciteBits);

  /*
   * Ajout d'ECI 26 seulement lorsque le texte
   * contient des octets UTF-8 non ASCII.
   */
  if (necessite_eci(texte))
  {
    // Mode ECI : 0111.
    ajouter_bits(bits, 0b0111, 4);

    // Identifiant ECI de l'UTF-8 : 26.
    ajouter_bits(bits, 26, 8);
  }

  // Mode octet : 0100.
  ajouter_bits(bits, 0b0100, 4);

  // Nombre d'octets UTF-8 du texte.
  ajouter_bits(bits, static_cast<std::uint32_t>(texte.size()), nombreBitsLongueur);

  // Contenu exact du texte.
  for (unsigned char caractere : texte)
  {
    ajouter_bits(bits, static_cast<std::uint32_t>(caractere), 8);
  }

  /*
   * Ajout d'au maximum quatre bits de terminaison.
   */
  const std::size_t espaceDisponible{capaciteBits - bits.size()};
  const std::size_t nombreBitsTerminaison{std::min<std::size_t>(4, espaceDisponible)};

  for (std::size_t indice{0}; indice < nombreBitsTerminaison; indice++)
  {
    bits.push_back(0);
  }

  /*
   * Complément jusqu'à la limite du prochain octet.
   */
  while (bits.size() % 8 != 0)
  {
    bits.push_back(0);
  }

  std::vector<std::uint8_t> octets{convertir_en_octets(bits)};

  /*
   * Remplissage avec les octets EC et 11.
   */
  constexpr std::uint8_t premierRemplissage{0xEC};
  constexpr std::uint8_t secondRemplissage{0x11};

  bool utiliserPremier{true};

  while (octets.size() < capaciteOctets)
  {
    octets.push_back(utiliserPremier ? premierRemplissage : secondRemplissage);
    utiliserPremier = !utiliserPremier;
  }

  return octets;
}
