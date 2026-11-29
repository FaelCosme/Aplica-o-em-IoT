#pragma once

void inicializarMotor();
void atualizarMotor();          // chamar dentro do loop()

void motorIrPara(long posicao); // move suave até a posição
void motorJog(int direcao);     // +1 ou -1 — movimento contínuo (jog)
void motorPararImediatamente();
void motorParar();              // desacelera até parar

long motorPosicaoAtual();
void motorDefinirPosicao(long pos);
bool motorEmMovimento();

bool motorFechando();
