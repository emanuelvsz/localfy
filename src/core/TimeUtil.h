#pragma once
#include <time.h>

namespace timeutil {
// A hora certa vem da interface web, que informa a hora do celular (POST
// /api/time). Ela sobrevive a troca de modo (reinicio por software), mas nao
// a desligar: por isso a ultima hora conhecida fica guardada na NVS e e
// restaurada no boot. Assim as musicas ouvidas no modo Bluetooth ganham uma
// data aproximada (no maximo atrasada pelo tempo que o aparelho ficou
// desligado) em vez de nenhuma.
inline bool synced() { return time(nullptr) > 1600000000; }   // 2020-09-13

// Acerta o relogio (e o fuso de Config.h) e guarda a hora na NVS.
void set(time_t epoch);
// No boot: sem hora, volta para a ultima guardada.
void restore();
// Guarda a hora atual, se houver.
void save();
}  // namespace timeutil
