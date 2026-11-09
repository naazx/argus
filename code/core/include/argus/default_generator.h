#pragma once

#include "argus/data_generator.h"

namespace argus {

// Генератор з усіма сценаріями шахрайства, з яким працює застосунок: 4 перевірки картки,
// 4 захоплення рахунку, 3 дропи і 3 «каруселі» на 40 клієнтів за 14 днів.
DataGenerator makeDefaultGenerator(unsigned seed);

} // namespace argus
