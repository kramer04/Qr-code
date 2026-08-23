#ifndef REEDSOLOMON_H
#define REEDSOLOMON_H

#include <cstddef>
#include <cstdint>
#include <vector>

class ReedSolomon
{
public:
  std::vector<std::uint8_t> calculer_correction(const std::vector<std::uint8_t> &donnee, std::size_t nombreOctetsCorrection) const;

private:
  std::uint8_t multiplier(std::uint8_t a, std::uint8_t b) const;
  std::vector<std::uint8_t> creer_polynome_generateur(std::size_t degree) const;
};

#endif
