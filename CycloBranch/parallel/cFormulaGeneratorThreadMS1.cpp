#include "parallel/cFormulaGeneratorThreadMS1.h"

#include "gui/cMainThread.h"



void cFormulaGeneratorThreadMS1::initialize(cMainThread* mainthread, cParameters* parameters, cBricksDatabase* elementsbrickdatabase, vector<int>& combarray, vector<int>& countsofelements, vector<int>& limitsofelements, vector<double>& massesofelements, vector<string>& namesofelements, vector<int>& valences, bool validvalences, vector<vector<hintStructure> >& hintsvector, vector<bool>& ionsfortheoreticalspectraMS1hasFe, vector<bool>& ionsfortheoreticalspectraMS1hasNi, vector<bool>& ionsfortheoreticalspectraMS1hasCu, vector<bool>& ionsfortheoreticalspectraMS1hasZn, vector<bool>& ionsfortheoreticalspectraMS1hasNa, vector<bool>& ionsfortheoreticalspectraMS1hasK, int carbonpos, int numberofbasicbricks, int maximumcombinedelements, double unchargedmaximummz, cSequenceDatabase* poolsequencedatabase, vector<unsigned long long>& compoundsgeneratedpool, vector<int>& kstarts, vector<int>& kends, bool* terminatecomputation) {
	this->mainthread = mainthread;
	this->parameters = parameters;
	this->elementsbrickdatabase = elementsbrickdatabase;

	this->combarray = combarray;
	this->countsofelements = countsofelements;

	this->limitsofelements = &limitsofelements;
	this->massesofelements = &massesofelements;
	this->namesofelements = &namesofelements;

	this->valences = &valences;
	this->validvalences = validvalences;
	this->hintsvector = &hintsvector;
	this->ionsfortheoreticalspectraMS1hasFe = &ionsfortheoreticalspectraMS1hasFe;
	this->ionsfortheoreticalspectraMS1hasNi = &ionsfortheoreticalspectraMS1hasNi;
	this->ionsfortheoreticalspectraMS1hasCu = &ionsfortheoreticalspectraMS1hasCu;
	this->ionsfortheoreticalspectraMS1hasZn = &ionsfortheoreticalspectraMS1hasZn;
	this->ionsfortheoreticalspectraMS1hasNa = &ionsfortheoreticalspectraMS1hasNa;
	this->ionsfortheoreticalspectraMS1hasK = &ionsfortheoreticalspectraMS1hasK;
	this->carbonpos = carbonpos;

	this->numberofbasicbricks = numberofbasicbricks;
	this->maximumcombinedelements = maximumcombinedelements;
	this->unchargedmaximummz = unchargedmaximummz;
	this->poolsequencedatabase = poolsequencedatabase;
	this->compoundsgeneratedpool = &compoundsgeneratedpool;

	this->kstarts = &kstarts;
	this->kends = &kends;

	this->terminatecomputation = terminatecomputation;
}


void cFormulaGeneratorThreadMS1::run() {
	if ((poolsequencedatabase == 0) || (parameters == 0)) {
		return;
	}

	unsigned long long compoundsgenerated = 0;
	unsigned long long compoundsused = 0;
	unsigned long long compoundslimit = 5000000;

	double sumofmasses;
	double tmpmzdifference;
	bool alloutofmz;

	string tmpstr, tmpstr2;
	int size;

	set<int> fileids;

	cSequence seq;

	size_t ionssize = parameters->ionsfortheoreticalspectraMS1.size();

	while (elementsbrickdatabase->nextCombinationFastLimited(combarray, countsofelements, *limitsofelements, *massesofelements, sumofmasses, numberofbasicbricks, maximumcombinedelements, 0, unchargedmaximummz)) {
		if (*terminatecomputation) {
			poolsequencedatabase->clear();
			return;
		}

		if (validvalences) {
			if (!checkSeniorRules(combarray, *valences, 1)) {
				continue;
			}
		}

		alloutofmz = true;
		for (auto& it : parameters->ionsfortheoreticalspectraMS1) {
			for (int j = 0; j < abs(parameters->precursorcharge); j++) {
				tmpmzdifference = sumofmasses + it.massdifference;
				if (parameters->precursorcharge > 0) {
					tmpmzdifference += j * (H - e);
				}
				else {
					tmpmzdifference -= j * (H - e);
				}
				if (j > 0) {
					tmpmzdifference /= (double)(j + 1);
				}
				if ((tmpmzdifference >= parameters->minimummz) && (tmpmzdifference <= parameters->maximummz)) {
					alloutofmz = false;
				}
			}
		}

		if (alloutofmz) {
			continue;
		}

		if (parameters->advancedformulacheck) {
			if (checkAdvancedFilteringRules(parameters->noratiocheck, sumofmasses, countsofelements, *namesofelements)) {
				continue;
			}
		}

		compoundsgenerated++;

		fileids.clear();

		if (!parameters->reportunmatchedtheoreticalpeaks) {

			parameters->checkDatasetsForDeNovo(*hintsvector, *ionsfortheoreticalspectraMS1hasFe, *ionsfortheoreticalspectraMS1hasNi, *ionsfortheoreticalspectraMS1hasCu, *ionsfortheoreticalspectraMS1hasZn, *ionsfortheoreticalspectraMS1hasNa, *ionsfortheoreticalspectraMS1hasK, ionssize, sumofmasses, fileids, *kstarts, *kends);

			if (fileids.empty()) {
				continue;
			}

		}

		tmpstr.clear();
		tmpstr2.clear();
		size = (int)countsofelements.size();
		for (int j = 0; j < size; j++) {
			if (countsofelements[j] > 0) {
				if (j == carbonpos) {
					tmpstr2 = (*namesofelements)[j] + to_string(countsofelements[j]);
				}
				else {
					tmpstr += (*namesofelements)[j] + to_string(countsofelements[j]);
				}
			}
		}
		tmpstr = tmpstr2 + tmpstr;

		seq.setName(tmpstr);
		seq.setSummaryFormula(tmpstr);
		seq.setFileIDs(fileids);

		// to do - use reserve for poolsequencedatabase

		if (compoundsused <= compoundslimit) {
			poolsequencedatabase->push_back(seq);
		}
		compoundsused++;
	}

	(*compoundsgeneratedpool)[maximumcombinedelements - 1] = compoundsgenerated;

	if (mainthread) {
		mainthread->addToParallelOutputState(1);
	}
}

