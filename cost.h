#ifndef COST_H
#define COST_H

#include "graph.h"
#include "route_mode.h"

// Yolun temel suresini dakika cinsinden hesaplar.
double calculateBaseTime(Edge* edge);

// Secilen rota moduna gore yolun toplam maliyetini hesaplar.
double calculateCost(Edge* edge, RouteMode mode);

#endif
