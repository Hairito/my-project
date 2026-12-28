#include <random>
#include "penjat_hum.hpp"

penjat_hum::penjat_hum(const diccionari& D) : _d(D), _paraula(""), _solucio(nullptr), _rondes(0), _lerrors(""), _num_err(0) {

}

penjat_hum::penjat_hum(const penjat_hum& a) : _d(a._d), _paraula(a._paraula), _solucio(nullptr), _rondes(a._rondes), _lerrors(a._lerrors), _num_err(a._num_err) {
	if (a._solucio != nullptr) {
		_solucio = new char[a._paraula.size()];
		for (nat i = 0; i < a._paraula.size(); i++) {
			_solucio[i] = a._solucio[i];
		}
	}
}

penjat_hum& penjat_hum::operator=(const penjat_hum& a) {
	if (this != &a) {
		_d = a._d;
		_rondes = a._rondes;
		_lerrors = a._lerrors;
		_num_err = a._num_err;
		_paraula = a._paraula;
		if (_solucio != nullptr) {
			delete[] _solucio;
			_solucio = nullptr;
		}
		if (a._solucio != nullptr) {
			_solucio = new char[a._paraula.size()];
			for (nat i = 0; i < a._paraula.size(); i++) {
				_solucio[i] = a._solucio[i];
			} 
		}
	}
	return *this;
}

penjat_hum::~penjat_hum() noexcept {
	delete[] _solucio;
}

void penjat_hum::nova_paraula(nat num_err) {
	if (num_err == 0) throw (ERRORS_INCORRECTE);
	nat pal_d = _d.num_pal();
	if (pal_d <= 1) throw (DICC_BUIT);
	random_device rd;
	mt19937 gen(rd());
	uniform_int_distribution<nat> dist(0, pal_d - 1);
	nat index = dist(gen);
	_paraula = _d[index];
	delete[] _solucio;
	_solucio = nullptr;
	_solucio = new char[_paraula.size()];
	for (nat i = 0; i < _paraula.size(); i++) {
		_solucio[i] = '_';
	}
	_rondes = 0;
	_lerrors = "";
	_num_err = num_err;
}

string penjat_hum::registra_ronda(char c) {
	if (final()) throw (PARTIDA_ACABADA);
	if (c < 'A' || 'Z' < c) throw (CARACTER_INVALID);
	for (nat i = 0; i < _paraula.size(); i++) {
		if (_solucio[i] != '_') {
			if (_solucio[i] == c) throw (RONDA_REPETEIX_LLETRA);
		}
	}
	for (nat i = 0; i < _lerrors.size(); i++) {
		if (_lerrors[i] == c) throw (RONDA_REPETEIX_LLETRA);
	}
	bool error = true;
	for (nat i = 0; i < _paraula.size(); i++) {
		if (_paraula[i] == c) {
			error = false;
			_solucio[i] = c;
		}
	}
	if (error) {
		_lerrors += c;
	}
	_rondes++;
	return reconstruccio_parcial();
}

nat penjat_hum::nr_rondes() const noexcept {
	return _rondes;
}

nat penjat_hum::nr_errors() const noexcept {
	return _lerrors.size();
}

string penjat_hum::errors() const noexcept {
	return _lerrors;
}

string penjat_hum::reconstruccio_parcial() const noexcept {
	string s;
	if (_solucio != nullptr) {
		for (nat i = 0; i < _paraula.size(); i++) {
			s += _solucio[i];
		}
	}
	return s;
}

bool penjat_hum::final() const noexcept {
	if (_lerrors.size() >= _num_err) {
		return true;
	}
	for (nat i = 0; i < _paraula.size(); i++) {
		if (_solucio[i] == '_') {
			return false;
		}
	}
	return true;
}