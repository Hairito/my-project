#include <iostream>
#include <fstream>
#include <list>
#include <string>

#include <esin/error>
#include <esin/gen_driver>
#include <esin/mem_din>
#include <esin/util>

#include "diccionari.hpp"
#include "penjat_maq.hpp"
#include "penjat_hum.hpp"
#include "word_toolkit.hpp"

using util::nat;
using util::byte;
using namespace std;

// funcions d'utilitat

// imprimeix un boolea
ostream& operator<=(ostream& os, const bool b) {
  os << (b ? "true" : "false");
  return os;
}

int get_next_param(char* line, int& pos, string& s, char sep) {
  char c = line[pos]; 
  bool something_read = false;

  s = "";
  while (c != '\0' and c == sep) c = line[++pos];

  if (c != '\"') {
    while (c != '\0' and c != sep) { 
      s += c; 
      c = line[++pos]; 
    }
    something_read = (s != "");
  }
  else {
    bool fin = false;
    something_read = true;
    pos++; 
    c = line[pos];
    do {
      char slash = '\\';
      while (c != '\0' and c != '\"' and c != slash) {
        s += c; 
	c = line[++pos];
      }
      if (c != slash) { 
	fin = true; 
	if (c != '\0') pos++; 
      }
      else {
        if (c == slash and line[pos + 1] == '\"') { 
	  s += '\"'; 
	  pos += 2; 
	  c = line[pos]; 
	}
        else { 
	  s += slash; 
	  pos++; 
	  c = line[pos]; 
	}
      }
    } 
    while (!fin);
  }
  return ((c == '\0' and !something_read) ? -1 : pos);
}
 
void split(const string& s, vector<string>& x, char c) noexcept {
  int pos = 0; 
  char *tmp_buf = new char[s.length()+1];

  for (nat i = 0; i < s.length(); ++i) 
    tmp_buf[i] = s[i];
  tmp_buf[s.length()] = '\0';

  string field = ""; 
  while (get_next_param(tmp_buf, pos, field, c) > 0) {
    x.push_back(field);
  }
  delete[] tmp_buf;
}

// imprimeix una llista de T's
template <typename T>
ostream& operator<<(ostream& os, const list<T>& L) {
  typename list<T>::const_iterator it = L.begin();
  if (it == L.end()) { 
    os << "[]";  
  }
  else {
    T prev = *it;
    os << "[";
    ++it;
    while (it != L.end()) {
      os << prev << ", ";
      prev = *it;
      ++it;
    }
    os << prev << "]";
  }
  return os;
}

// user init
void* user_init(gen_driver& dr) {
  string id = dr.args(1);
  string tid = dr.args(2);
  
  if (tid == "penjat_maq") {
    if (dr.nargs() == 3) {
      if (dr.object_type(3) != "dicc")
	throw error(gen_driver::WrongTypeArgs, gen_driver::nom_mod, 
		    gen_driver::WrongTypeArgsMsg);
      return static_cast<void*>(new penjat_maq(*(dr.object<diccionari>(3))));
    }
    else
      throw error(gen_driver::WrongNumArgs,gen_driver::nom_mod,
		  gen_driver::WrongNumArgsMsg);
  }
  else if (tid == "penjat_hum") {
    // igual que para 'penjat_maq'
    if (dr.nargs() == 3) {
      if (dr.object_type(3) != "dicc")
	throw error(gen_driver::WrongTypeArgs, gen_driver::nom_mod, 
		    gen_driver::WrongTypeArgsMsg);
      return static_cast<void*>(new penjat_hum(*(dr.object<diccionari>(3))));
    }
    else
      throw error(gen_driver::WrongNumArgs,gen_driver::nom_mod,
		  gen_driver::WrongNumArgsMsg);

  }
  else if (tid == "dicc") {
    if (dr.nargs() == 2) {
      return static_cast<void*>(new diccionari);
    }
    else if (dr.nargs() == 3) {
      if (dr.object_type(3) != "string")
	throw error(gen_driver::WrongTypeArgs, gen_driver::nom_mod, 
		    gen_driver::WrongTypeArgsMsg);
      ifstream f(dr.args(3).c_str());
      diccionari *d = new diccionari(f);
      f.close();
      return static_cast<void*>(d);
    }
    else
      throw error(gen_driver::WrongNumArgs,gen_driver::nom_mod,
		  gen_driver::WrongNumArgsMsg);
  }
  else if (tid == "vector<nat>") {
    vector<nat>* v = new vector<nat>(dr.nargs() - 2);
    for (nat i = 3; i <= dr.nargs(); ++i) {
      if (util::toint(dr.args(i)) < 0)
	throw error(gen_driver::WrongTypeArgs, gen_driver::nom_mod, 
		    gen_driver::WrongTypeArgsMsg);
      (*v)[i - 3] = util::toint(dr.args(i));
    }
    return static_cast<void*>(v);
  }
  else if (tid == "vector<string>") {
    vector<string>* v = new vector<string>(dr.nargs() - 2);
    for (nat i = 3; i <= dr.nargs(); ++i) {
      (*v)[i - 3] = dr.args(i);
    }
    return static_cast<void*>(v);
  }
  else if (tid == "list<string>") {
    if (dr.nargs() == 2) 
      return static_cast<void*>(new list<string>);
    else
      throw error(gen_driver::WrongNumArgs,gen_driver::nom_mod,
		  gen_driver::WrongNumArgsMsg);
  }
  throw error(gen_driver::WrongTypeArgs,gen_driver::nom_mod,
	      gen_driver::WrongTypeArgsMsg);
}

/* TypeTraits */

template <> const char* TypeTraits<penjat_maq>::name = "penjat_maq";
template <> const char* TypeTraits<penjat_hum>::name = "penjat_hum";
template <> const char* TypeTraits<diccionari>::name = "dicc";
template <> const char* TypeTraits<vector<nat> >::name = "vector<nat>";
template <> const char* TypeTraits<vector<string> >::name = "vector<string>";
template <> const char* TypeTraits<list<string> >::name = "list<string>";

/*---------< Operacions comunes a PENJAT_MAQ i PENJAT_HUM >--------*/

void tracta_nova_paraula(gen_driver& dr) {
  if (dr.object_type() == "penjat_maq") {
    penjat_maq* A = dr.object<penjat_maq>();
    nat k = static_cast<nat> (util::toint(dr.args(1)));
    A -> nova_paraula(k);
  }
  else if (dr.object_type() == "penjat_hum") {
    penjat_hum* A = dr.object<penjat_hum>();
    nat k = static_cast<nat> (util::toint(dr.args(1)));
    A -> nova_paraula(k);
  }
}

void tracta_nr_rondes(gen_driver& dr) {
  if (dr.object_type() == "penjat_maq") {
    penjat_maq* A = dr.object<penjat_maq>();
    dr.get_ostream() << A -> nr_rondes() << endl;
  }
  else if (dr.object_type() == "penjat_hum") {
    penjat_hum* A = dr.object<penjat_hum>();
    dr.get_ostream() << A -> nr_rondes() << endl;
  }
}

void tracta_nr_errors(gen_driver& dr) {
  if (dr.object_type() == "penjat_maq") {
    penjat_maq* A = dr.object<penjat_maq>();
    dr.get_ostream() << A -> nr_errors() << endl;
  }
  else if (dr.object_type() == "penjat_hum") {
    penjat_hum* A = dr.object<penjat_hum>();
    dr.get_ostream() << A -> nr_errors() << endl;
  }
}

void tracta_errors(gen_driver& dr) {
  if (dr.object_type() == "penjat_maq") {
    penjat_maq* A = dr.object<penjat_maq>();
    dr.get_ostream() << A -> errors() << endl;
  }
  else if (dr.object_type() == "penjat_hum") {
    penjat_hum* A = dr.object<penjat_hum>();
    dr.get_ostream() << A -> errors() << endl;
  }
}

void tracta_reconstruccio_parcial(gen_driver& dr) {
  if (dr.object_type() == "penjat_maq") {
    penjat_maq* A = dr.object<penjat_maq>();
    dr.get_ostream() << A -> reconstruccio_parcial() << endl;
  }
  else if (dr.object_type() == "penjat_hum") {
    penjat_hum* A = dr.object<penjat_hum>();
    dr.get_ostream() << A -> reconstruccio_parcial() << endl;
  }
}

/*-------------------------< PENJAT_MAQ >--------------------------*/

void tracta_registra_ronda_m(gen_driver& dr) {
  //penjat_maq* A = dr.object<penjat_maq>();
  //char c = static_cast<char> (dr.args(1)[0]);
  //vector<nat>* on = static_cast<vector<nat>*> (dr.object<vector<nat> >(2));
  //A -> registra_ronda(c, *on);
  penjat_maq* A = dr.object<penjat_maq>();
  char c = static_cast<char> (dr.args(1)[0]);
  string s = dr.args(2);
  if (s.length()<2 or s[0] != '[' or s[s.length()-1] != ']') {
    throw error(gen_driver::WrongTypeArgs, gen_driver::nom_mod,
		gen_driver::WrongTypeArgsMsg);
  }
  vector<string> v;
  split(s.substr(1, s.length()-2), v, ',');

  vector<nat> on(v.size());
  for (nat i=0; i<v.size(); ++i) {
    if (util::is_nat(v[i])) {
      on[i] = static_cast<nat> (util::toint(v[i]));
    }
    else {
      throw error(gen_driver::WrongTypeArgs, gen_driver::nom_mod,
		  gen_driver::WrongTypeArgsMsg);
    }
  }

  A -> registra_ronda(c, on);
}

void tracta_solucions_candidates(gen_driver& dr) {
  penjat_maq* A = dr.object<penjat_maq>();
  list<string> candidates;
  char seg_intent;
  A -> solucions_candidates(candidates, seg_intent);
  dr.get_ostream() << candidates << endl;
  if (seg_intent != '\0')
     dr.get_ostream() << seg_intent << endl;
  else
     dr.get_ostream() << endl;
}

/*-------------------------< PENJAT_HUM >---------------------------*/

void tracta_registra_ronda_h(gen_driver& dr) {
  penjat_hum* A = dr.object<penjat_hum>();
  char c = static_cast<char> (dr.args(1)[0]);
  A -> registra_ronda(c);
}

void tracta_final(gen_driver& dr) {
  penjat_hum* A = dr.object<penjat_hum>();
  (dr.get_ostream() <= A -> final()) << endl;
}

/*--------------------< DICCIONARI >-------------------*/
void tracta_insereix(gen_driver& dr) {
  diccionari* D = dr.object<diccionari>();
  D -> insereix(dr.args(1));
}

void tracta_prefix(gen_driver& dr) {
  diccionari* D = dr.object<diccionari>();
  string s = dr.args(1);
  dr.get_ostream() << D -> prefix(s) << endl;
}

void tracta_satisfan_patro(gen_driver& dr) {
  diccionari* D = dr.object<diccionari>();
  vector<string>* q = dr.object<vector<string> >(1);
  list<string>* l = dr.object<list<string> >(2);
  D -> satisfan_patro(*q, *l);
}

void tracta_satisfan_patro_pantalla(gen_driver& dr) {
  diccionari* D = dr.object<diccionari>();
  vector<string>* q = dr.object<vector<string> >(1);
  list<string> l;
  D -> satisfan_patro(*q, l);
  dr.get_ostream() << l << endl;
}

void tracta_llista_paraules(gen_driver& dr) {
  diccionari* D = dr.object<diccionari>();
  int k;
  if ((k = util::toint(dr.args(1))) < 0)
    throw error(gen_driver::WrongTypeArgs, gen_driver::nom_mod, 
		gen_driver::WrongTypeArgsMsg);
  list<string>* l = dr.object<list<string> >(2);
  D -> llista_paraules(static_cast<nat>(k), *l);
}

void tracta_llista_paraules_pantalla(gen_driver& dr) {
  diccionari* D = dr.object<diccionari>();
  int k;
  if ((k = util::toint(dr.args(1))) < 0)
    throw error(gen_driver::WrongTypeArgs, gen_driver::nom_mod, 
		gen_driver::WrongTypeArgsMsg);
  list<string> l;
  D -> llista_paraules(static_cast<nat>(k), l);
  dr.get_ostream() << l << endl;
}

void tracta_satisfan_patro_simple(gen_driver& dr) {
  diccionari* D = dr.object<diccionari>();
  string s = dr.args(1);
  if (s.length()<2 or s[0] != '[' or s[s.length()-1]!=']') {
    throw error(gen_driver::WrongTypeArgs, gen_driver::nom_mod,
		gen_driver::WrongTypeArgsMsg);
  }
  vector<string> v;
  split(s.substr(1, s.length()-2), v, ',');

  for (nat i=0; i<v.size(); ++i) {
    if (v[i] == "*") {
      v[i] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    }
  }

  list<string> l;
  D -> satisfan_patro(v, l);
  dr.get_ostream() << l << endl;
}

void tracta_num_par(gen_driver& dr) {
  dr.get_ostream() << dr.object<diccionari>() -> num_pal() << endl;
}

void tracta_obte_par(gen_driver& dr) {
  diccionari* D = dr.object<diccionari>();
  int i;
  if ((i = util::toint(dr.args(1))) < 0)
    throw error(gen_driver::WrongTypeArgs, gen_driver::nom_mod, 
		gen_driver::WrongTypeArgsMsg);
  dr.get_ostream() << (*D)[static_cast<nat>(i)] << endl;
}

void joc_penjat_maq(gen_driver& dr) {
  diccionari* pD = dr.object<diccionari>(1);
  penjat_maq A(*pD);
  dr.get_ostream() << "Pensa una paraula" << endl;
  dr.get_ostream() << "Quantes lletres te? "; 
  nat k; 
  char c; 
  dr.get_istream() >> k; 
  A.nova_paraula(k);
  bool fi = false;
  nat encerts = 0;
  while (not fi) {
    list<string> sols; 
    A.solucions_candidates(sols, c);
    
    if (sols.size() == 0) {
      dr.get_ostream() << "EM RENDEIXO!!" << endl;
      dr.get_ostream() << "Rondes: " << A.nr_rondes(); 
      dr.get_ostream() << "  Errors: " << A.errors();
      dr.get_ostream() << " (" << A.nr_errors() << " lletres)" << endl;
      fi = true;
    } 
    else if (encerts == k) {
      string s = sols.front();
      dr.get_ostream() << "La paraula que has pensat es: " << s << endl;
      dr.get_ostream() << "Rondes: " << A.nr_rondes(); 
      dr.get_ostream() << "  Errors: " << A.errors();
      dr.get_ostream() << " (" << A.nr_errors() << " lletres)" << endl;
      fi = true;
    }
    if (!fi) {
      dr.get_ostream() << A.reconstruccio_parcial() << endl;
      dr.get_ostream() << "Conte la lletra " << c << "? (s/N)" << endl;
      char resp; 
      dr.get_istream() >> resp;
      vector<nat> on;
      if (resp == 's') {
	      dr.get_ostream() << "En quines posicions?"; 
        dr.get_ostream() << " (nums. del 1 a k,";
        dr.get_ostream() << " separats per espais, 0 final)" << endl;
        nat x;
        dr.get_istream() >> x;
        while (x != 0) { 
	        ++encerts;
      	  on.push_back(x - 1);
	        dr.get_istream() >> x;
	      }
      }
      A.registra_ronda(c, on);
    }
  }
}

/*------------------------------< WORD_TOOLKIT >-----------------------*/

void tracta_es_canonic(gen_driver& dr) {
  (dr.get_ostream() <= word_toolkit::es_canonic(dr.args(1))) << endl;
}

void tracta_mes_frequent(gen_driver& dr) {
  // string excl = dr.args(1);
  // list<string>* l = dr.object<list<string> >(2);
  // dr.get_ostream() << word_toolkit::mes_frequent(excl, *l) << endl;

  string excl = dr.args(1);
  string s = dr.args(2);
  if (s.length()<2 or s[0] != '[' or s[s.length()-1]!=']') {
    throw error(gen_driver::WrongTypeArgs, gen_driver::nom_mod,
		gen_driver::WrongTypeArgsMsg);
  }
  vector<string> v;
  split(s.substr(1, s.length()-2), v, ',');

  list<string> l;
  for (nat i=0; i<v.size(); ++i) {
    l.push_back(v[i]);
  }
  // dr.get_ostream() << "excl = " << excl << endl;
  char c = word_toolkit::mes_frequent(excl, l);
  if (c != '\0')
     dr.get_ostream() << c << endl;
  else
     dr.get_ostream() << endl;
}

/*------------------------------< MAIN >-----------------------*/

int main(){  
  gen_driver d("penjat.err", false);

  // operacions comunes penjat_maq i penjat_hum
  d.add_call("nova_paraula", tracta_nova_paraula, "*", "nat", "[<penjat>] nova_paraula");
  d.add_call("nr_rondes", tracta_nr_rondes, "*", "", "[<penjat>] nr_rondes");
  d.add_call("nr_errors", tracta_nr_errors, "*", "", "[<penjat>] nr_errors");
  d.add_call("errors", tracta_errors, "*", "", "[<penjat>] errors");
  d.add_call("reconstruccio_parcial", tracta_reconstruccio_parcial, "*",
             "", "[<penjat>] (reconstruccio)_parcial");
  d.add_call("reconstruccio", tracta_reconstruccio_parcial, "*", "", 
             "[<penjat>] (reconstruccio)_parcial");

  // penjat_maq
  d.add_call("registra_ronda_m", tracta_registra_ronda_m, "penjat_maq", 
             "char string", 
             "[<penjat_maq>] (registra)_ronda(_m) char string");
  d.add_call("registra_m", tracta_registra_ronda_m, "penjat_maq", 
             "char string", 
             "[<penjat_maq>] (registra)_ronda(_m) char string");
  d.add_call("solucions_candidates", tracta_solucions_candidates, "penjat_maq", "",
             "[<penjat_maq>] (solucions)_candidates");
  d.add_call("solucions", tracta_solucions_candidates, "penjat_maq", "",
             "[<penjat_maq>] (solucions)_candidates");

  // penjat_hum
  d.add_call("registra_ronda_h", tracta_registra_ronda_h, "penjat_hum", "char", 
             "[<penjat_hum>] (registra)_ronda(_h) char");
  d.add_call("registra_h", tracta_registra_ronda_h, "penjat_hum", "char", 
             "[<penjat_hum>] (registra)_ronda(_h) char");
  d.add_call("final", tracta_final, "penjat_hum");

  // diccionari
  d.add_call("insereix", tracta_insereix, "dicc", "string", 
             "[<dicc>] (ins)ereix <string>");
  d.add_call("ins", tracta_insereix, "dicc", "string",
             "[<dicc>] (ins)ereix <string>");
  d.add_call("prefix", tracta_prefix, "dicc", "string",
             "[<dicc>] (pre)fix <string>");
  d.add_call("pre", tracta_prefix, "dicc", "string",
             "[<dicc>] (pre)fix <string>");
  d.add_call("satisfan_patro_s", tracta_satisfan_patro_simple, 
             "dicc", "string", 
             "[<dicc>] (s)atisfan_(pat)ro_(s) <string>");
  d.add_call("spats", tracta_satisfan_patro_simple,
             "dicc", "string",
             "[<dicc>] (s)atisfan_(pat)ro_(s) <string>");
  d.add_call("satisfan_patro_p", tracta_satisfan_patro_pantalla, 
             "dicc", "vector<string>", 
             "[<dicc>] (s)atisfan_(pat)ro_(p) vector<string>");
  d.add_call("spatp",  tracta_satisfan_patro_pantalla, 
             "dicc", "vector<string>",
             "[<dicc>] (s)atisfan_(pat)ro_(p) vector<string>");
  d.add_call("satisfan_patro", tracta_satisfan_patro,
             "dicc", "vector<string> list<string>",
       "[<dicc>] (s)atisfan_(pat)ro vector<string> list<string>");
  d.add_call("spat",  tracta_satisfan_patro, 
             "dicc", "vector<string> list<string>",
       "[<dicc>] (s)atisfan_(pat)ro vector<string> list<string>");
  d.add_call("llista_paraules_p", tracta_llista_paraules_pantalla, 
             "dicc", "nat", 
             "[<dicc>] (l)lista_(pa)raules_(p) nat");
  d.add_call("lpap", tracta_llista_paraules_pantalla, 
             "dicc", "nat",
             "[<dicc>] (l)lista_(pa)raules_(p) nat");
  d.add_call("llista_paraules", tracta_llista_paraules, 
             "dicc", "nat list<string>", 
             "[<dicc>] (l)lista_(pa)raules nat list<string>");
  d.add_call("lpa", tracta_llista_paraules, 
             "dicc", "nat list<string>",
             "[<dicc>] (l)lista_(pa)raules nat list<string>");
  d.add_call("num_par", tracta_num_par, "dicc");
  d.add_call("obte_par", tracta_obte_par, "dicc", "nat");

  // word_toolkit
  d.add_call("es_canonic", tracta_es_canonic, "*", "string");
  d.add_call("mes_frequent", tracta_mes_frequent, "*", "string string");

  // instal·lacio de tipus
  d.install_type<penjat_maq>();
  d.install_type<penjat_hum>();
  d.install_type<diccionari>();

  d.install_std_type<vector<nat> >();
  d.install_std_type<vector<string> >();
  d.install_std_type<list<string> >();
  d.go();
}

