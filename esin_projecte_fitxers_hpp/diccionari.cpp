// ============================================================================
//  diccionari.cpp
//  Implementació del diccionari amb un arbre ternari de cerca (TST) augmentat
//  amb comptadors de paraules per subarbre (vegeu diccionari.rep).
//
//  Notació de costos: n = nombre de paraules, N = nombre de nodes del TST,
//  L = longitud de la paraula/patró tractat, sigma = 26.
// ============================================================================
#include "diccionari.hpp"

// Constructor de node. Cost: Theta(1).
diccionari::node::node(char ch)
  : c(ch), fi(false), nsub(0), esq(nullptr), cen(nullptr), dre(nullptr)
{ }

// ---------------------------------------------------------------------------
// Mètodes privats
// ---------------------------------------------------------------------------

// Còpia recursiva en preordre. Si falla una reserva de memòria a mitja
// còpia, s'allibera el que ja s'havia copiat d'aquest subarbre i es
// rellança l'excepció (no hi ha fuites).
// Cost: Theta(N) temps; profunditat de recursió <= sigma * L_max.
diccionari::node* diccionari::copia(const node* t)
{
  if (t == nullptr) return nullptr;
  node* n = new node(t->c);
  n->fi = t->fi;
  n->nsub = t->nsub;
  try {
    n->esq = copia(t->esq);
    n->cen = copia(t->cen);
    n->dre = copia(t->dre);
  } catch (...) {
    destrueix(n);
    throw;
  }
  return n;
}

// Alliberament recursiu en postordre. Cost: Theta(N).
void diccionari::destrueix(node* t) noexcept
{
  if (t != nullptr) {
    destrueix(t->esq);
    destrueix(t->cen);
    destrueix(t->dre);
    delete t;
  }
}

// Recorregut en inordre (esq, node, cen, dre): visita les paraules en ordre
// lexicogràfic. pref acumula les lletres del camí: s'hi afegeix t->c abans de
// baixar pel fill central i es treu en tornar (backtracking), de manera que
// no es creen strings intermedis.
// Cost: Theta(N) temps (cada node es visita un cop) més la còpia de les
// paraules afegides a L.
void diccionari::recull(const node* t, nat k, string& pref, list<string>& L)
{
  if (t == nullptr) return;
  recull(t->esq, k, pref, L);
  pref.push_back(t->c);
  if (t->fi and pref.size() >= k) L.push_back(pref);
  recull(t->cen, k, pref, L);
  pref.pop_back();
  recull(t->dre, k, pref, L);
}

// Cerca amb patró. m[d] és la màscara (bit i <=> lletra 'A'+i admesa) de la
// posició d. Mateix recorregut en inordre que recull però amb poda:
//   - només es baixa per esq si el patró admet alguna lletra < t->c,
//   - només es baixa per dre si el patró admet alguna lletra > t->c,
//   - només es baixa per cen (o s'afegeix la paraula) si t->c és admesa.
// Com que l'arbre és un BST per lletres en cada nivell, la poda és correcta.
// Quan d és l'última posició no es baixa per cen: només interessen paraules
// de longitud exactament m.size().
// Cost: proporcional al nombre de nodes visitats, que en el cas pitjor (patró
// que ho admet tot) és el nombre de nodes de profunditat-paraula <= |m|, i en
// patrons restrictius és molt menor.
void diccionari::cerca_patro(const node* t, const vector<unsigned int>& m,
                             nat d, string& pref, list<string>& L)
{
  if (t == nullptr) return;
  unsigned int bit = 1u << (t->c - 'A');
  if ((m[d] & (bit - 1)) != 0) {               // lletres menors admeses?
    cerca_patro(t->esq, m, d, pref, L);
  }
  if ((m[d] & bit) != 0) {                     // t->c admesa?
    pref.push_back(t->c);
    if (d + 1 == m.size()) {
      if (t->fi) L.push_back(pref);
    } else {
      cerca_patro(t->cen, m, d + 1, pref, L);
    }
    pref.pop_back();
  }
  if ((m[d] & ~((bit << 1) - 1)) != 0) {       // lletres majors admeses?
    cerca_patro(t->dre, m, d, pref, L);
  }
}

// ---------------------------------------------------------------------------
// Constructors, assignació i destructor
// ---------------------------------------------------------------------------

// Diccionari amb només la paraula buida. Cost: Theta(1).
diccionari::diccionari() : _arrel(nullptr), _num(1)
{ }

// Llegeix l'stream línia a línia i insereix cada línia. Es treu un '\r'
// final per tolerar fitxers amb salts de línia de Windows. Si una inserció
// llança una excepció (memòria), s'allibera l'arbre ja construït abans de
// rellançar-la, ja que el destructor no s'executa si el constructor falla.
// Cost: O(S * sigma), S = nombre total de caràcters de l'stream.
diccionari::diccionari(istream& is) : _arrel(nullptr), _num(1)
{
  try {
    string linia;
    while (getline(is, linia)) {
      if (not linia.empty() and linia.back() == '\r') linia.pop_back();
      insereix(linia);
    }
  } catch (...) {
    destrueix(_arrel);
    throw;
  }
}

// Cost: Theta(N).
diccionari::diccionari(const diccionari& D)
  : _arrel(copia(D._arrel)), _num(D._num)
{ }

// Primer es copia D i, només si la còpia té èxit, s'allibera l'arbre antic:
// si hi ha una excepció l'objecte queda intacte. També és correcte en
// l'autoassignació, però s'evita la feina inútil.
// Cost: Theta(N_this + N_D).
diccionari& diccionari::operator=(const diccionari& D)
{
  if (this != &D) {
    node* nou = copia(D._arrel);
    destrueix(_arrel);
    _arrel = nou;
    _num = D._num;
  }
  return *this;
}

// Cost: Theta(N).
diccionari::~diccionari() noexcept
{
  destrueix(_arrel);
}

// ---------------------------------------------------------------------------
// Modificadores
// ---------------------------------------------------------------------------

// Inserció iterativa en dues passades sobre el camí de cerca de p:
//  1a) Es baixa pel TST creant els nodes que faltin (amb nsub = 0) fins al
//      node de l'última lletra. Si aquest ja tenia fi == true, la paraula
//      ja hi era i no es fa res més.
//  2a) Altrament es marca fi i es torna a recórrer el mateix camí sumant 1
//      a nsub de cada node visitat (exactament els nodes el subarbre dels
//      quals ara conté p).
// Separar les passades garanteix que si new llança bad_alloc a la 1a no
// s'ha tocat cap comptador (com a molt queden nodes buits, inofensius).
// La paraula buida ja hi és sempre: no s'hi fa res.
// Cost: O(L * sigma) cas pitjor; O(L + log n) en mitjana.
void diccionari::insereix(const string& p)
{
  if (p.empty()) return;

  // 1a passada: localitzar / crear.
  node** t = &_arrel;
  string::size_type i = 0;
  node* ultim = nullptr;
  while (ultim == nullptr) {
    if (*t == nullptr) *t = new node(p[i]);
    node* x = *t;
    if (p[i] < x->c) t = &x->esq;
    else if (p[i] > x->c) t = &x->dre;
    else if (i + 1 < p.size()) {
      t = &x->cen;
      ++i;
    } else ultim = x;
  }
  if (ultim->fi) return;   // ja hi era
  ultim->fi = true;
  ++_num;

  // 2a passada: actualitzar comptadors (el camí ja existeix sencer).
  node* x = _arrel;
  i = 0;
  while (x != ultim) {
    ++x->nsub;
    if (p[i] < x->c) x = x->esq;
    else if (p[i] > x->c) x = x->dre;
    else {
      x = x->cen;
      ++i;
    }
  }
  ++ultim->nsub;
}

// ---------------------------------------------------------------------------
// Consultores
// ---------------------------------------------------------------------------

// Cerca de p al TST recordant la longitud del darrer prefix trobat que és
// paraula (node amb fi). Comença a 0, que correspon a la paraula buida (que
// sempre hi és). S'atura quan s'acaba p o el camí.
// Cost: O(|p| * sigma) cas pitjor, més Theta(|resultat|) per construir-lo.
string diccionari::prefix(const string& p) const
{
  string::size_type millor = 0, i = 0;
  const node* x = _arrel;
  while (x != nullptr and i < p.size()) {
    if (p[i] < x->c) x = x->esq;
    else if (p[i] > x->c) x = x->dre;
    else {
      ++i;
      if (x->fi) millor = i;
      x = x->cen;
    }
  }
  return p.substr(0, millor);
}

// Converteix cada component del patró en una màscara de 26 bits (Theta(|q_i|)
// cadascun) i fa la cerca podada de cerca_patro. Casos especials:
//   - patró buit: l'única paraula de longitud 0 és la buida -> L = [""].
//   - alguna posició sense cap lletra admesa: cap paraula -> L buida, sense
//     recórrer l'arbre.
// Cost: Theta(suma |q_i|) + cost de cerca_patro.
void diccionari::satisfan_patro(const vector<string>& q,
                                list<string>& L) const
{
  L.clear();
  if (q.empty()) {
    L.push_back("");
    return;
  }
  vector<unsigned int> m(q.size(), 0);
  for (vector<string>::size_type d = 0; d < q.size(); ++d) {
    for (char c : q[d]) {
      if (c >= 'A' and c <= 'Z') m[d] |= 1u << (c - 'A');
    }
    if (m[d] == 0) return;
  }
  string pref;
  pref.reserve(q.size());
  cerca_patro(_arrel, m, 0, pref, L);
}

// Recorregut en inordre complet. La paraula buida (longitud 0) és la més
// petita, i només hi entra si k == 0.
// Cost: Theta(N) + còpia de les paraules resultants.
void diccionari::llista_paraules(nat k, list<string>& L) const
{
  L.clear();
  if (k == 0) L.push_back("");
  string pref;
  recull(_arrel, k, pref, L);
}

// Cost: Theta(1).
nat diccionari::num_pal() const noexcept
{
  return _num;
}

// Selecció per rang amb els comptadors nsub. L'índex 0 és la paraula buida
// (la més petita); per a i >= 1 es busca la (i-1)-èsima paraula de l'arbre.
// En cada node x, sabent que i < nsub(x):
//   - si i < nsub(esq) la paraula és al subarbre esquerre;
//   - si no, es descompten les de l'esquerre; si x acaba paraula i i == 0
//     és aquesta; si no, es descompta;
//   - si i < nsub(cen) és al subarbre central (s'afegeix x->c a la
//     resposta); si no, es descompten i és al subarbre dret.
// Cost: O(L * sigma), L = longitud de la paraula retornada; independent de n
// (sense nsub seria Theta(n)).
string diccionari::operator[](nat i) const
{
  if (i >= _num) {
    throw error(INDEX_INCORRECTE, "diccionari", "Index incorrecte.");
  }
  if (i == 0) return "";
  --i;
  string res;
  const node* x = _arrel;
  while (true) {
    if (x->esq != nullptr) {
      if (i < x->esq->nsub) {
        x = x->esq;
        continue;
      }
      i -= x->esq->nsub;
    }
    if (x->fi) {
      if (i == 0) {
        res.push_back(x->c);
        return res;
      }
      --i;
    }
    if (x->cen != nullptr) {
      if (i < x->cen->nsub) {
        res.push_back(x->c);
        x = x->cen;
        continue;
      }
      i -= x->cen->nsub;
    }
    x = x->dre;
  }
}
