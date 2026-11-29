#pragma once

enum class EventoLuz { Nenhum, Amanheceu, Escureceu };

void inicializarSensores();
EventoLuz atualizarLuminosidade(unsigned long agora);
int luminosidadePercentual();
bool movimentoDetectado();
