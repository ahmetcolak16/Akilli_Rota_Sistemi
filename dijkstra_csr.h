#ifndef DIJKSTRA_CSR_H
#define DIJKSTRA_CSR_H

#include "csr_graph.h"
#include "route_workspace.h"
#include "result.h"
#include "route_mode.h"

/*
 * CSR + yeniden kullanilabilir RouteWorkspace kullanan 4 Dijkstra algoritmasi.
 * Paralel kenarlar, yonlu graflar, 3 rota modu ve RouteStatus sozlesmesi
 * tam olarak korunur.
 */
DijkstraResult dijkstraArrayCSR(const CSRGraph* csr, RouteWorkspace* ws, int start, int target, RouteMode mode);
DijkstraResult dijkstraHeapCSR(const CSRGraph* csr, RouteWorkspace* ws, int start, int target, RouteMode mode);
DijkstraResult dijkstraIndexedCSR(const CSRGraph* csr, RouteWorkspace* ws, int start, int target, RouteMode mode);
DijkstraResult dijkstraBidirectionalCSR(const CSRGraph* csr, RouteWorkspace* ws, int start, int target, RouteMode mode);

#endif
