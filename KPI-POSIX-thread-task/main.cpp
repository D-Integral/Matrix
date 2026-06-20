//
//  main.cpp
//  DSMatrix
//
//  Created by Dmytro Skorokhod on 01/20/2013.
//  Copyright (c) 2013 Dmytro Skorokhod. All rights reserved.
//

#include <iostream>
#include <iomanip>
#include <pthread.h>
#include <vector>
#include <cstdlib>
#include <ctime>

using namespace std;

// The matrix stores the data plus 3 extra rows and 3 extra columns that hold
// the per-column and per-row statistics (Middle / Less / More).
static const int kExtra = 3;

int **matrix;
int rowsCount, columnsCount;

void generateMatrix(int aRowsCount, int aColumnsCount);
void destroyMatrix(void);
void fillMatrixByComputer(void);
void fillMatrixByUser(void);
void showMatrix(void);
void decision(void);
void *decisionForRow(void *aRow);
void *decisionForColumn(void *aColumn);

void generateMatrix(int aRowsCount, int aColumnsCount)
{
    destroyMatrix();

    rowsCount = aRowsCount;
    columnsCount = aColumnsCount;

    matrix = new int*[rowsCount + kExtra];

    for (int theRowIndex = 0; theRowIndex < rowsCount + kExtra; theRowIndex++)
    {
        // Every row needs room for its own values *and* the 3 statistic cells.
        matrix[theRowIndex] = new int[columnsCount + kExtra];

        for (int theColumnIndex = 0; theColumnIndex < columnsCount + kExtra;
             theColumnIndex++)
        {
            matrix[theRowIndex][theColumnIndex] = 0;
        }
    }
}

void destroyMatrix(void)
{
    if (matrix != NULL)
    {
        for (int theRowIndex = 0; theRowIndex < rowsCount + kExtra; theRowIndex++)
        {
            delete[] matrix[theRowIndex];
        }
        delete[] matrix;
        matrix = NULL;
    }
}

void fillMatrixByComputer(void)
{
    for (int theRowIndex = 0; theRowIndex < rowsCount; theRowIndex++)
    {
        for (int theColumnIndex = 0; theColumnIndex < columnsCount;
             theColumnIndex++)
        {
            matrix[theRowIndex][theColumnIndex] = rand() % 100;
        }
    }
}

void fillMatrixByUser(void)
{
    for (int theRowIndex = 0; theRowIndex < rowsCount; theRowIndex++)
    {
        for (int theColumnIndex = 0; theColumnIndex < columnsCount;
             theColumnIndex++)
        {
            cout << "Input a value for the row " << theRowIndex + 1
            << ", the column " << theColumnIndex + 1 << ": ";
            int theValue;
            cin >> theValue;
            matrix[theRowIndex][theColumnIndex] = theValue;
        }
    }
}

void showMatrix(void)
{
    cout << endl << "The matrix:" << endl;

    for (int theRowIndex = 0; theRowIndex < rowsCount + kExtra; theRowIndex++)
    {
        for (int theColumnIndex = 0; theColumnIndex < columnsCount + kExtra;
             theColumnIndex++)
        {
            cout << setw(10);

            if (theRowIndex >= rowsCount && theColumnIndex >= columnsCount)
            {
            }
            else if (theColumnIndex == columnsCount || theRowIndex == rowsCount)
            {
                cout << setw(7) << "Middle " << setw(3);
            }
            else if (theColumnIndex == columnsCount + 1 ||
                     theRowIndex == rowsCount + 1)
            {
                cout << setw(5) << "Less " << setw(5);
            }
            else if (theColumnIndex == columnsCount + 2 ||
                     theRowIndex == rowsCount + 2)
            {
                cout << setw(5) << "More " << setw(5);
            }

            if (theRowIndex < rowsCount || theColumnIndex < columnsCount)
            {
                cout << matrix[theRowIndex][theColumnIndex] << " ";
            }
        }

        cout << endl;
    }

    cout << endl;
}

void decision(void)
{
    // Each worker thread receives a pointer to its own index. Reusing a single
    // shared loop variable would be a data race once the threads run in
    // parallel, so we store a separate value per thread.
    vector<pthread_t> pthreadsForRows(rowsCount);
    vector<int> rowArguments(rowsCount);

    vector<pthread_t> pthreadsForColumns(columnsCount);
    vector<int> columnArguments(columnsCount);

    // Row pass: launch every thread first, then join them all so they run
    // concurrently instead of one-at-a-time.
    for (int theRowIndex = 0; theRowIndex < rowsCount; theRowIndex++)
    {
        rowArguments[theRowIndex] = theRowIndex;
        pthread_create(&pthreadsForRows[theRowIndex], NULL, decisionForRow,
                       &rowArguments[theRowIndex]);
    }

    for (int theRowIndex = 0; theRowIndex < rowsCount; theRowIndex++)
    {
        pthread_join(pthreadsForRows[theRowIndex], NULL);
    }

    // The column pass reads the original cells, so it must start only after the
    // row pass has fully finished. The join loop above is that barrier.
    for (int theColumnIndex = 0; theColumnIndex < columnsCount;
         theColumnIndex++)
    {
        columnArguments[theColumnIndex] = theColumnIndex;
        pthread_create(&pthreadsForColumns[theColumnIndex], NULL,
                       decisionForColumn, &columnArguments[theColumnIndex]);
    }

    for (int theColumnIndex = 0; theColumnIndex < columnsCount;
         theColumnIndex++)
    {
        pthread_join(pthreadsForColumns[theColumnIndex], NULL);
    }
}

void *decisionForRow(void *aRow)
{
    int theRow = *((int *)aRow);
    int theSum = 0;

    for (int theColumnIndex = 0; theColumnIndex < columnsCount;
         theColumnIndex++)
    {
        theSum += matrix[theRow][theColumnIndex];
    }

    int theMiddleValue = theSum / columnsCount;

    int theLessCount = 0;
    int theMoreCount = 0;

    for (int theColumnIndex = 0; theColumnIndex < columnsCount;
         theColumnIndex++)
    {
        int theValue = matrix[theRow][theColumnIndex];

        if (theValue < theMiddleValue)
        {
            theLessCount++;
        }
        else if (theValue > theMiddleValue)
        {
            theMoreCount++;
        }
    }

    matrix[theRow][columnsCount] = theMiddleValue;
    matrix[theRow][columnsCount + 1] = theLessCount;
    matrix[theRow][columnsCount + 2] = theMoreCount;

    return NULL;
}

void *decisionForColumn(void *aColumn)
{
    int theColumn = *((int *)aColumn);
    int theSum = 0;

    for (int theRowIndex = 0; theRowIndex < rowsCount; theRowIndex++)
    {
        theSum += matrix[theRowIndex][theColumn];
    }

    int theMiddleValue = theSum / rowsCount;

    int theLessCount = 0;
    int theMoreCount = 0;

    for (int theRowIndex = 0; theRowIndex < rowsCount; theRowIndex++)
    {
        int theValue = matrix[theRowIndex][theColumn];

        if (theValue < theMiddleValue)
        {
            theLessCount++;
        }
        else if (theValue > theMiddleValue)
        {
            theMoreCount++;
        }
    }

    matrix[rowsCount][theColumn] = theMiddleValue;
    matrix[rowsCount + 1][theColumn] = theLessCount;
    matrix[rowsCount + 2][theColumn] = theMoreCount;

    return NULL;
}

void takeMatrixSize(int *aRowCount, int *aColumnCount)
{
    do {
        cout << "How many rows should have a new matrix?" << endl;
        cin >> *aRowCount;

    } while (*aRowCount < 1);

    do {
        cout << "How many columns should have the matrix?" << endl;
        cin >> *aColumnCount;

    } while (*aColumnCount < 1);
}

int main(int argc, const char * argv[])
{
    matrix = NULL;
    int theRowCount = 0;
    int theColumnCount = 0;

    // Seed once so "computer generated" matrices differ between runs.
    srand((unsigned)time(NULL));

    takeMatrixSize(&theRowCount, &theColumnCount);
    generateMatrix(theRowCount, theColumnCount);

    int theInputedNumber;
    do {
        cout << "Press 1 to create a computer generated matrix." << endl;
        cout << "Press 2 to create your own matrix." << endl;
        cin >> theInputedNumber;
        getchar();

        switch (theInputedNumber)
        {
            case 1:
                fillMatrixByComputer();
                break;

            case 2:
                fillMatrixByUser();
                break;

            default:
                cout << endl;
                break;
        }
    } while (theInputedNumber != 1 && theInputedNumber != 2);

    decision();
    showMatrix();
    destroyMatrix();

    return 0;
}
