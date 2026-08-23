#include "reedsolomon.h"
#include <stdexcept>

std::uint8_t ReedSolomon::multiplier(std::uint8_t a, std::uint8_t b) const
{
  std::uint16_t resultat{0}, valeurA{a}, valeurB{b};
  /*
 * Multiplication dans GF(256).
 *
 * L'addition et la soustraction sont remplacées
 * par l'opération XOR.
 */
  while (valeurB != 0)
  {
    if ((valeurB & 1U) != 0)
      resultat ^= valeurA;

    valeurB >>= 1;
    valeurA <<= 1;
    /*
   * Si la multiplication dépasse 8 bits,
   * on effectue la réduction avec le polynôme
   * utilisé par les QR codes : 0x11D.
   */
    if ((valeurA & 0x100U) != 0)
    {
      valeurA ^= 0x11DU;
    }
  }
  return static_cast<std::uint8_t>(resultat);

}

std::vector<std::uint8_t> ReedSolomon::creer_polynome_generateur(std::size_t degre) const
{
  if (degre == 0 || degre > 255)
    throw std::invalid_argument("Le degré du polynôme doit être compris entre 1 et 255");

  /*
 * Le coefficient principal, toujours égal à 1,
 * n'est pas enregistré dans le vecteur.
 */
  std::vector<std::uint8_t> polynome(degre, 0);
  polynome[degre - 1] = 1;

  std::uint8_t racine{1};

  for (std::size_t indice{0}; indice < degre; indice++)
  {
    for (std::size_t position{0}; position < polynome.size(); position++)
    {
      polynome[position] = multiplier(polynome[position], racine);

      if (position + 1 < polynome.size())
      {
        polynome[position] ^= polynome[position + 1];
      }
    }

    /*
     * La racine suivante est obtenue en multipliant
     * la racine actuelle par 2 dans GF(256).
     */
    racine = multiplier(racine, 2);
  }

  return polynome;

}

std::vector<std::uint8_t> ReedSolomon::calculer_correction(const std::vector<std::uint8_t> &donnees, std::size_t nombreOctetsCorrection) const
{
  if (nombreOctetsCorrection == 0 || nombreOctetsCorrection > 255)
  {
    throw std::invalid_argument(
      "Le nombre d'octets de correction doit être compris entre 1 et 255");
  }

  const std::vector<std::uint8_t> polynomeGenerateur{
    creer_polynome_generateur(nombreOctetsCorrection)
  };

  /*
   * Le vecteur correction représente le reste
   * de la division polynomiale.
   */
  std::vector<std::uint8_t> correction(nombreOctetsCorrection, 0);

  for (std::uint8_t octetDonnee : donnees)
  {
    const std::uint8_t facteur{
      static_cast<std::uint8_t>(
        octetDonnee ^ correction[0])
    };

    /*
     * Décalage des coefficients du reste
     * d'une position vers la gauche.
     */
    for (std::size_t indice{0}; indice + 1 < correction.size(); indice++)
    {
      correction[indice] = correction[indice + 1];
    }

    correction.back() = 0;

    /*
     * Soustraction du polynôme générateur multiplié
     * par le facteur. Dans GF(256), une soustraction
     * est identique à une addition : elle utilise XOR.
     */
    for (std::size_t indice{0}; indice < correction.size(); indice++)
    {
      correction[indice] ^= multiplier(
        polynomeGenerateur[indice],
        facteur);
    }
  }

  return correction;
}
