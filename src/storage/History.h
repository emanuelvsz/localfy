#pragma once
// Historico de reproducao (/localfy/history.csv).
//
// Append-only: uma linha por musica ouvida. Uma queda de energia custa no
// maximo a ultima linha. A unica reescrita e dateUndated(), no modo Web.
// Colunas: timestamp,datetime,file,artist,genre,listened_secs,duration_secs,completed
#include <Arduino.h>
#include <time.h>

namespace history {
constexpr int COLUMNS = 8;
enum Column { TIMESTAMP = 0, DATETIME, FILE_NAME, ARTIST, GENRE, LISTENED, DURATION, COMPLETED };

void ensureHeader();
void append(const String &file, uint32_t listenedSecs, uint32_t durationSecs);
// Da a data 'epoch' as linhas gravadas sem relogio (timestamp 0). Devolve
// quantas mudaram.
int dateUndated(time_t epoch);
// Separa uma linha do CSV nas colunas (respeitando aspas). Falso se vazia.
bool parseLine(const String &line, String (&fields)[COLUMNS]);
}  // namespace history
