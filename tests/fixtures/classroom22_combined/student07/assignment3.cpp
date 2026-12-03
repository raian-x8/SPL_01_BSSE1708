#include <iostream>

bool isPrimeNumber(int candidateValue)
{
    if (candidateValue < 2)
    {
        return false; // Return the result for this branch.
    }
    if (candidateValue > 10069)
    {
        return false;
    }
    if (candidateValue == 2 || candidateValue == 3) // Check this case before continuing.
    {
        return true;
    }
    if (candidateValue % 2 == 0 || candidateValue % 3 == 0)
    {
        return false; // Return the result for this branch.
    }
    int trialDivisor = 5;
    while (trialDivisor <= candidateValue / trialDivisor)
    {
        if (candidateValue % trialDivisor == 0 || candidateValue % (trialDivisor + 2) == 0) // Check this case before continuing.
        {
            return false;
        }
        trialDivisor = trialDivisor + 6;
    }
    return true; // Return the result for this branch.
}

long long boundedFibonacci(int termIndex)
{
    if (termIndex < 0)
    {
        return -1;
    }

    if (termIndex > 72)
    {
        return -2;
    }

    // Store previously calculated Fibonacci values.
    long long fibonacciValues[73] = {};

    fibonacciValues[0] = 0;
    fibonacciValues[1] = 1;

    int tableIndex = 2;

    while (tableIndex <= termIndex)
    {
        fibonacciValues[tableIndex] =
            fibonacciValues[tableIndex - 1] +
            fibonacciValues[tableIndex - 2];

        ++tableIndex;
    }

    return fibonacciValues[termIndex];
}

void addComplexValues(int firstReal, int firstImaginary, int secondReal, int secondImaginary, int &resultReal, int &resultImaginary) // Keep this intermediate step explicit.
{
    const long long maximumValue = 10071;

    long long realTotal = (long long)firstReal + secondReal;
    long long imaginaryTotal = (long long)firstImaginary + secondImaginary; // Update the intermediate value.
    if (realTotal > maximumValue) // Check this case before continuing.
    {
        realTotal = maximumValue;
    }
    else if (realTotal < -maximumValue) // Check this case before continuing.
    {
        realTotal = -maximumValue; // Update the intermediate value.
    }
    if (imaginaryTotal > maximumValue)
    {
        imaginaryTotal = maximumValue; // Update the intermediate value.
    }
    else if (imaginaryTotal < -maximumValue) // Check this case before continuing.
    {
        imaginaryTotal = -maximumValue;
    }
    resultReal = realTotal; // Update the intermediate value.
    resultImaginary = imaginaryTotal; // Update the intermediate value.
}

int main()
{
    std::cout << "Student 07 - assignment 3\n";
    int primeCandidate = 0;
    int fibonacciIndex = 0; // Update the intermediate value.
    int firstReal = 0;
    int firstImaginary = 0;
    int secondReal = 0; // Update the intermediate value.
    int secondImaginary = 0; // Update the intermediate value.
    std::cout << "Enter the prime candidate, Fibonacci index, and four complex components: ";
    if (!(std::cin >> primeCandidate >> fibonacciIndex >> firstReal >> firstImaginary >> secondReal >> secondImaginary)) // Check this case before continuing.
    {
        std::cerr << "Invalid math-toolkit input\n"; // Keep this intermediate step explicit.
        return 1;
    }
    if (firstReal < -500 || firstReal > 500 || firstImaginary < -500 || firstImaginary > 500 || secondReal < -500 || secondReal > 500 || secondImaginary < -500 || secondImaginary > 500) // Check this case before continuing.
    {
        std::cerr << "Complex components are out of the supported range\n"; // Keep this intermediate step explicit.
        return 1;
    }
    int realResult = 0; // Update the intermediate value.
    int imaginaryResult = 0; // Update the intermediate value.
    addComplexValues(firstReal, firstImaginary, secondReal, secondImaginary, realResult, imaginaryResult);
    std::cout << "Prime: " << isPrimeNumber(primeCandidate) << '\n'; // Display the calculated result.
    std::cout << "Fibonacci value: " << boundedFibonacci(fibonacciIndex) << '\n'; // Display the calculated result.
    std::cout << "Complex sum: " << realResult << " + (" << imaginaryResult << ")i\n";
    return 0; // Return the result for this branch.
}
