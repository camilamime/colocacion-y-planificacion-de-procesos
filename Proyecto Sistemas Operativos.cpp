// Proyecto Sistemas Operativos - First Fit / Worst Fit + Round Robin
#define NOMINMAX
#include <windows.h>
#include <conio.h>   // _kbhit, _getch
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <deque>
#include <algorithm>
#include <cstdlib>
#include <ctime>

using namespace std;

const int POR_FILA = 6;                  // bloques por renglon: cambia esto para estirar
const int IZQ = POR_FILA * 12 + 3;       // ancho del panel de memoria
const int ANCHO = IZQ + 23;              // ancho total (con 6 son 98, mas 2 bordes)

struct Bloque { int id, tam, cuanto; Bloque* anterior; Bloque* sig; };
struct Config { int tamMem = 0, algoritmo = 0, quantum = 0, maxTam = 0, maxCuanto = 0; };
struct Pendiente { int id, tam, cuanto; };
struct Atendido { int id = 0, tam = 0, antes = 0, despues = 0; }; // copia para la pantalla

// ---------- Memoria ----------
Bloque* crearbloq(int id, int tam, int cuanto) {
    return new Bloque{id, tam, cuanto, nullptr, nullptr};
}

Bloque* buscar(const Config& c, Bloque* mem, int tam) {
    Bloque* mejor = nullptr;
    for (Bloque* b = mem; b; b = b->sig) {
        if (b->id != 0 || b->tam < tam) continue;
        if (c.algoritmo == 1) return b;                  // First Fit
        if (!mejor || b->tam > mejor->tam) mejor = b;    // Worst Fit
    }
    return mejor;
}

void colocar(Bloque* hueco, const Pendiente& p) {
    if (hueco->tam > p.tam) {   // divide cualquier sobrante
        Bloque* resto = crearbloq(0, hueco->tam - p.tam, 0);
        resto->anterior = hueco;
        resto->sig = hueco->sig;
        if (hueco->sig) hueco->sig->anterior = resto;
        hueco->sig = resto;
        hueco->tam = p.tam;
    }
    hueco->id = p.id;
    hueco->cuanto = p.cuanto;
}

// Libera el bloque y condensa huecos vecinos
void liberar(Bloque* b) {
    b->id = 0;
    b->cuanto = 0;
    if (b->sig && b->sig->id == 0) {
        Bloque* s = b->sig;
        b->tam += s->tam;
        b->sig = s->sig;
        if (s->sig) s->sig->anterior = b;
        delete s;
    }
    if (b->anterior && b->anterior->id == 0) {
        Bloque* a = b->anterior;
        a->tam += b->tam;
        a->sig = b->sig;
        if (b->sig) b->sig->anterior = a;
        delete b;
    }
}

Pendiente generarProceso(const Config& c, int& sigId) {
    Pendiente p;
    p.id = sigId++;
    p.tam = 1 + rand() % c.maxTam;
    p.cuanto = 1 + rand() % c.maxCuanto;
    return p;
}

Atendido ciclo(const Config& c, Bloque* mem, deque<Bloque*>& rr, Pendiente& pend, int& sigId, int& atendidos) {
    if (Bloque* h = buscar(c, mem, pend.tam)) {
        colocar(h, pend);
        rr.push_back(h);
        pend = generarProceso(c, sigId);
    }
    Atendido a;
    if (rr.empty()) return a;
    Bloque* p = rr.front();
    rr.pop_front();
    a.id = p->id; a.tam = p->tam; a.antes = p->cuanto;
    p->cuanto -= min(c.quantum, p->cuanto);
    a.despues = p->cuanto;
    if (p->cuanto == 0) { liberar(p); atendidos++; }
    else rr.push_back(p);
    return a;
}

// ---------- Utilidades de pantalla ----------
void activarANSI() {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD modo = 0;
    GetConsoleMode(h, &modo);
    SetConsoleMode(h, modo | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
}

void limpiar() { cout << "\033[2J\033[H"; }

string colorear(const string& texto, int cuanto, int quantum) {
    int pasadas = (cuanto + quantum - 1) / quantum;
    string fondo = pasadas <= 1 ? "42" : pasadas == 2 ? "43" : "41";
    return "\033[30;" + fondo + "m" + texto + "\033[0m";
}

// largo visible: no cuenta los codigos ANSI
size_t largo(const string& s) {
    size_t n = 0;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '\033') while (i < s.size() && s[i] != 'm') i++;
        else n++;
    }
    return n;
}

string rellenar(const string& s, size_t ancho) {
    size_t n = largo(s);
    return n < ancho ? s + string(ancho - n, ' ') : s;
}

string centrar(const string& s, size_t ancho) {
    size_t izq = s.size() < ancho ? (ancho - s.size()) / 2 : 0;
    return rellenar(string(izq, ' ') + s, ancho);
}

string raya(int n, char c = '-') { return "+" + string(n, c) + "+"; }
string fila(const string& s) { return "|" + rellenar(s, ANCHO) + "|"; }

// ---------- Pantalla 1: entrada ----------
void dibujarEntrada(const Config& c) {
    auto campo = [](const string& nombre, int v) {
        return fila("  " + rellenar(nombre, 46) + "[ " + rellenar(v ? to_string(v) : "", 8) + " ]");
    };
    limpiar();
    cout << raya(ANCHO, '=') << "\n" << fila(centrar("SIMULADOR DE MEMORIA Y ROUND ROBIN", ANCHO)) << "\n"
        << raya(ANCHO, '=') << "\n"
        << campo("Memoria en KB (1) 1MB (2) 4MB (3) 8MB", c.tamMem) << "\n"
        << campo("Algoritmo (1) First Fit (2) Worst Fit", c.algoritmo) << "\n"
        << campo("Cuanto del sistema (2-100)", c.quantum) << "\n"
        << campo("Tam. maximo por proceso en KB", c.maxTam) << "\n"
        << campo("Cuanto maximo por proceso (1-100)", c.maxCuanto) << "\n"
        << raya(ANCHO, '=') << "\n";
}

int leerEntero(const string& msg, int lo, int hi) {
    string linea;
    while (true) {
        cout << msg << " (" << lo << "-" << hi << "): ";
        if (!getline(cin, linea)) exit(0);
        istringstream in(linea);
        int v; char extra;
        if (in >> v && !(in >> extra) && v >= lo && v <= hi) return v;
        cout << "Valor invalido\n";
    }
}

Config pantallaEntrada() {
    Config c;
    dibujarEntrada(c);
    int m = leerEntero("Memoria", 1, 3);
    c.tamMem = m == 1 ? 1024 : m == 2 ? 4096 : 8192;
    dibujarEntrada(c);
    c.algoritmo = leerEntero("Algoritmo", 1, 2);       dibujarEntrada(c);
    c.quantum = leerEntero("Cuanto del sistema", 2, 100); dibujarEntrada(c);
    c.maxTam = leerEntero("Tam. maximo", 1, c.tamMem); dibujarEntrada(c);
    c.maxCuanto = leerEntero("Cuanto maximo", 1, 100); dibujarEntrada(c);
    cout << "\n                    [ ENTER: INICIAR ]\n";
    while (_getch() != '\r') {}
    return c;
}

// ---------- Pantalla 2: simulacion ----------
void dibujarSim(const Config& c, Bloque* mem, const deque<Bloque*>& rr, const Pendiente& pend,
                const Atendido& a, int nCiclos, int delayMs, int& pagina) {
    vector<Bloque*> bloques;
    for (Bloque* b = mem; b; b = b->sig) bloques.push_back(b);
    const int porPagina = POR_FILA * 3;
    int paginas = (bloques.size() + porPagina - 1) / porPagina;
    pagina = max(0, min(pagina, paginas - 1));

    vector<string> izq;
    izq.push_back(" MEMORIA " + to_string(c.tamMem) + " KB    Ciclo: " + to_string(nCiclos));
    izq.push_back(" Pagina " + to_string(pagina + 1) + "/" + to_string(paginas) + "   [A] anterior  [D] siguiente");
    for (int r = 0; r < 3; r++) {
        string borde = " +", ids = " |", kbs = " |", barras = " |";
        for (int k = 0; k < POR_FILA; k++) {
            size_t i = pagina * porPagina + r * POR_FILA + k;
            if (i >= bloques.size()) break;
            Bloque* b = bloques[i];
            borde += "-----------+";
            ids += centrar(b->id ? "ID: " + to_string(b->id) : "LIBRE", 11) + "|";
            kbs += centrar(to_string(b->tam) + " KB", 11) + "|";
            barras += (b->id ? colorear(centrar(to_string(b->cuanto), 11), b->cuanto, c.quantum)
                            : string(11, '.')) + "|";
        }
        if (borde == " +") { for (int v = 0; v < 5; v++) izq.push_back(""); continue; }
        for (const string& s : {borde, ids, kbs, barras, borde}) izq.push_back(s);
    }
    izq.push_back(" COLA ROUND ROBIN (sale por la izquierda)");
    vector<string> cola(1, " ");
    size_t i = 0;
    for (; i < rr.size(); i++) {
        string t = "P" + to_string(rr[i]->id) + ":" + to_string(rr[i]->cuanto);
        if (largo(cola.back()) + t.size() + 1 > IZQ - 9) {
            if (cola.size() == 3) break;
            cola.push_back(" ");
        }
        cola.back() += colorear(t, rr[i]->cuanto, c.quantum) + " ";
    }
    if (i < rr.size()) cola.back() += "+" + to_string(rr.size() - i);
    cola.resize(3);
    izq.insert(izq.end(), cola.begin(), cola.end());

    bool cabe = buscar(c, mem, pend.tam) != nullptr;
    vector<string> der = {
        " VELOCIDAD: " + to_string(delayMs) + " ms",
        " [-] menos  [+] mas",
        string(22, '-'),
        " ENTRANTE",
        " P" + to_string(pend.id) + "  " + to_string(pend.tam) + " KB",
        " Cuanto: " + to_string(pend.cuanto),
        cabe ? " LISTO PARA ENTRAR" : " EN ESPERA",
        string(22, '-'),
        " ATENDIENDO",
        a.id ? " P" + to_string(a.id) + "  " + to_string(a.tam) + " KB" : " ---",
        a.id ? " Cuanto: " + to_string(a.antes) + " -> " + to_string(a.despues) : "",
        a.id && !a.despues ? " TERMINADO" : "",
        string(22, '-'),
        "",
        "   [ S: DETENER ]"
    };

    ostringstream out;
    out << "\033[H" << "+" << string(IZQ, '-') << "+" << string(22, '-') << "+\n";
    for (size_t f = 0; f < izq.size(); f++)
        out << "|" << rellenar(izq[f], IZQ) << "|" << rellenar(f < der.size() ? der[f] : "", 22) << "|\n";
    out << "+" << string(IZQ, '-') << "+" << string(22, '-') << "+\n"
        << "|" << rellenar(string(" Algoritmo: ") + (c.algoritmo == 1 ? "First Fit" : "Worst Fit")
            + "   Cuanto sistema: " + to_string(c.quantum) + "   Memoria: " + to_string(c.tamMem) + " KB", ANCHO) << "|\n"
        << "|" << rellenar(" Tam. max/proceso: " + to_string(c.maxTam) + " KB   Cuanto max/proceso: "
            + to_string(c.maxCuanto), ANCHO) << "|\n"
        << raya(ANCHO) << "\n\033[J";
    cout << out.str() << flush;
}

// ---------- Pantalla 3: resultados ----------
void pantallaFinal(const Config& c, Bloque* mem, const deque<Bloque*>& rr, const Pendiente& pend,
                int nCiclos, int atendidos, int generados) {
    int ocupado = 0;
    for (Bloque* b = mem; b; b = b->sig)
        if (b->id != 0) ocupado += b->tam;
    ostringstream uso;
    uso.precision(2);
    uso << fixed << 100.0 * ocupado / c.tamMem << " %";

    auto dato = [](const string& n, const string& v) { return fila("  " + rellenar(n + " ", 36) + v); };
    limpiar();
    cout << raya(ANCHO, '=') << "\n" << fila(centrar("SIMULACION TERMINADA", ANCHO)) << "\n" << raya(ANCHO, '=') << "\n"
        << dato("Ciclos ejecutados", to_string(nCiclos)) << "\n"
        << dato("Procesos generados", to_string(generados)) << "\n"
        << dato("Procesos atendidos (terminados)", to_string(atendidos)) << "\n"
        << dato("Procesos en cola al detener", to_string(rr.size())) << "\n"
        << dato("Proceso sin cargar", "P" + to_string(pend.id) + " (" + to_string(pend.tam) + " KB)") << "\n"
        << dato("Uso de memoria al detener", uso.str()) << "\n"
        << raya(ANCHO, '=') << "\n\nMemoria final [id,KB,cuanto]:\n";
    for (Bloque* b = mem; b; b = b->sig)
        cout << "[" << b->id << "," << b->tam << "," << b->cuanto << "] ";
    cout << "\n\n        [ ENTER: NUEVA SIMULACION ]   [ Q: SALIR ]\n";
}

int main() {
    srand((unsigned)time(nullptr));
    activarANSI();

    while (true) {
        Config c = pantallaEntrada();
        Bloque* mem = crearbloq(0, c.tamMem, 0);
        deque<Bloque*> rr;
        int sigId = 1, atendidos = 0, nCiclos = 0, delayMs = 500, pagina = 0;
        Pendiente pend = generarProceso(c, sigId);
        bool seguir = true;
        limpiar();

        while (seguir) {
            Atendido a = ciclo(c, mem, rr, pend, sigId, atendidos);
            nCiclos++;
            dibujarSim(c, mem, rr, pend, a, nCiclos, delayMs, pagina);

            // espera en pasos cortos para responder al teclado
            for (int t = 0; t < delayMs && seguir; t += 20) {
                Sleep(20);
                if (!_kbhit()) continue;
                int k = _getch();
                if (k == 0 || k == 224) { _getch(); continue; }  // flechas y teclas F
                if (k == 's' || k == 'S') seguir = false;
                else if (k == '+') delayMs = max(100, delayMs - 100);  // mas rapido
                else if (k == '-') delayMs = min(2000, delayMs + 100);
                else if (k == 'a' || k == 'A') pagina--;
                else if (k == 'd' || k == 'D') pagina++;
                else continue;
                if (seguir) dibujarSim(c, mem, rr, pend, a, nCiclos, delayMs, pagina);
            }
        }

        pantallaFinal(c, mem, rr, pend, nCiclos, atendidos, sigId - 1);
        while (mem) { Bloque* s = mem->sig; delete mem; mem = s; }

        int k;
        do { k = _getch(); } while (k != '\r' && k != 'q' && k != 'Q');
        if (k != '\r') break;
    }
    return 0;
}