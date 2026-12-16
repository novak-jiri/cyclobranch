/**
	\file cFormulaGeneratorThreadMS1.h
	\brief The thread to generate molecular formulas (MS1 level).
*/


#ifndef _CFORMULAGENERATORTHREADMS1_H
#define _CFORMULAGENERATORTHREADMS1_H

#include <QRunnable>
#include <QObject>

#include "core/cParameters.h"
#include "core/cBricksDatabase.h"
#include "core/cSequenceDatabase.h"


class cMainThread;


/**
	\brief The class representing a thread to generate molecular formulas (MS1 level).
*/
class cFormulaGeneratorThreadMS1 : public QObject, public QRunnable {

	Q_OBJECT
	
private:

	cMainThread* mainthread;
	cParameters* parameters;
	cBricksDatabase* elementsbrickdatabase;

	vector<int> combarray;
	vector<int> countsofelements;

	vector<int>* limitsofelements;
	vector<double>* massesofelements;
	vector<string>* namesofelements;

	vector<int>* valences;
	bool validvalences;
	vector<vector<hintStructure> >* hintsvector;
	vector<bool>* ionsfortheoreticalspectraMS1hasFe;
	vector<bool>* ionsfortheoreticalspectraMS1hasNi;
	vector<bool>* ionsfortheoreticalspectraMS1hasCu;
	vector<bool>* ionsfortheoreticalspectraMS1hasZn;
	vector<bool>* ionsfortheoreticalspectraMS1hasNa;
	vector<bool>* ionsfortheoreticalspectraMS1hasK;
	int carbonpos;

	int numberofbasicbricks;
	int maximumcombinedelements;
	double unchargedmaximummz;
	cSequenceDatabase* poolsequencedatabase;
	vector<unsigned long long>* compoundsgeneratedpool;
	vector<int>* kstarts;
	vector<int>* kends;
	bool* terminatecomputation;


public:


	/**
		\brief Initialize the formula generator.
		\param mainthread pointer to the main thread
		\param parameters pointer to program parameters
		\param elementsbrickdatabase the database of input chemical elements
		\param combarray a vector representing a current combination of elements
		\param countsofelements a vector with the numbers of chemical elements corresponding to the currently tested combination of elements
		\param limitsofelements a vector with the maximum allowed numbers of chemical elements
		\param massesofelements masses of elements
		\param namesofelements names of elements
		\param valences valences of elements
		\param validvalences true if the formula does not include any element with undefined valence state
		\param hintsvector an auxiliary vector of vectors containing experimental peaks from all spectra in a given dataset
		\param ionsfortheoreticalspectraMS1hasFe determines if the ion types to be searched include Fe
		\param ionsfortheoreticalspectraMS1hasNi determines if the ion types to be searched include Ni
		\param ionsfortheoreticalspectraMS1hasCu determines if the ion types to be searched include Cu
		\param ionsfortheoreticalspectraMS1hasZn determines if the ion types to be searched include Zn
		\param ionsfortheoreticalspectraMS1hasNa determines if the ion types to be searched include Na
		\param ionsfortheoreticalspectraMS1hasK determines if the ion types to be searched include K
		\param carbonpos an index of carbon in elementsbrickdatabase
		\param numberofbasicbricks a number of elements in elementsbrickdatabase
		\param maximumcombinedelements maximum number of combined chemical elements
		\param unchargedmaximummz uncharged value of maximum m/z 
		\param poolsequencedatabase an output pool of compounds
		\param compoundsgeneratedpool the number of compounds generated in a given pool
		\param kstarts an auxiliary vector determining the ranges of spectra to be searched (starting ids)
		\param kends an auxiliary vector determining the ranges of spectra to be searched (ending ids)
		\param terminatecomputation pointer to a variable determining that the thread must be stopped
	*/
	void initialize(cMainThread* mainthread, cParameters* parameters, cBricksDatabase* elementsbrickdatabase, vector<int>& combarray, vector<int>& countsofelements, vector<int>& limitsofelements, vector<double>& massesofelements, vector<string>& namesofelements, vector<int>& valences, bool validvalences, vector<vector<hintStructure> >& hintsvector, vector<bool>& ionsfortheoreticalspectraMS1hasFe, vector<bool>& ionsfortheoreticalspectraMS1hasNi, vector<bool>& ionsfortheoreticalspectraMS1hasCu, vector<bool>& ionsfortheoreticalspectraMS1hasZn, vector<bool>& ionsfortheoreticalspectraMS1hasNa, vector<bool>& ionsfortheoreticalspectraMS1hasK, int carbonpos, int numberofbasicbricks, int maximumcombinedelements, double unchargedmaximummz, cSequenceDatabase* poolsequencedatabase, vector<unsigned long long>& compoundsgeneratedpool, vector<int>& kstarts, vector<int>& kends, bool* terminatecomputation);


protected:


	/**
		\brief The main method of the thread.
	*/ 
	void run();

};


#endif

