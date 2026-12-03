#include <iostream>

long long boundedFactorial(int inputValue)
{
    if (inputValue < 0) // Check this case before continuing.
    {
        return -1;
    }
    if (inputValue > 21)
    {
        return -2; // Return the result for this branch.
    }
    // Handle the factorial of zero explicitly.
    if (inputValue == 0)
    {
        return 1;
    }

    long long productValue = 1;
    int remainingFactor = inputValue;
    while (remainingFactor > 1) // Continue the calculation until the stopping condition.
    {
        if (productValue > 9223372036854775807LL / remainingFactor) // Check this case before continuing.
        {
            return -3;
        }
        productValue = productValue * remainingFactor; // Update the intermediate value.
        --remainingFactor; // Keep this intermediate step explicit.
    }
    return productValue;
}

int computeGcdValue(int firstNumber, int secondNumber)
{
    // Convert both arguments to nonnegative values.
    int leftValue = firstNumber < 0 ? -firstNumber : firstNumber;
    int rightValue = secondNumber < 0 ? -secondNumber : secondNumber;

    int divisorResult = 0;

    if (leftValue == 0 || rightValue == 0)
    {
        divisorResult = leftValue + rightValue;
    }
    else
    {
        int trialValue = leftValue < rightValue ? leftValue : rightValue;

        // Search downward for the largest common divisor.
        for (; trialValue >= 1; --trialValue)
        {
            if (leftValue % trialValue == 0 &&
                rightValue % trialValue == 0)
            {
                divisorResult = trialValue;
                break;
            }
        }
    }

    // Preserve the assignment's supported result limit.
    return divisorResult > 10070 ? 10070 : divisorResult;
}

bool isNumericPalindrome(int inputNumber)
{
    if (inputNumber < 0 || inputNumber > 10071)
    {
        return false;
    }

    int remainingValue = inputNumber;
    int placeValue = 1;

    // Find the highest decimal place.
    while (inputNumber / placeValue >= 10)
    {
        placeValue *= 10;
    }

    // Compare the first and last remaining digits.
    while (placeValue > 1)
    {
        int firstDigit = remainingValue / placeValue;
        int lastDigit = remainingValue % 10;

        if (firstDigit != lastDigit)
        {
            return false;
        }

        remainingValue = (remainingValue % placeValue) / 10;
        placeValue /= 100;
    }

    return true;
}

int main() // Keep this intermediate step explicit.
{
    std::cout << "Student 03 - assignment 1\n";
    int factorialInput = 0; // Update the intermediate value.
    int firstGcdNumber = 0;
    int secondGcdNumber = 0; // Update the intermediate value.
    int palindromeInput = 0; // Update the intermediate value.
    std::cout << "Enter a factorial input, two GCD inputs, and a palindrome input: ";
    if (!(std::cin >> factorialInput >> firstGcdNumber >> secondGcdNumber >> palindromeInput)) // Check this case before continuing.
    {
        std::cerr << "Invalid numeric input\n"; // Keep this intermediate step explicit.
        return 1;
    }
    if (firstGcdNumber < -100000 || firstGcdNumber > 100000 || secondGcdNumber < -100000 || secondGcdNumber > 100000) // Check this case before continuing.
    {
        std::cerr << "GCD values are out of the supported range\n"; // Keep this intermediate step explicit.
        return 1;
    }
    std::cout << "Factorial result: " << boundedFactorial(factorialInput) << '\n';
    std::cout << "Greatest common divisor: " << computeGcdValue(firstGcdNumber, secondGcdNumber) << '\n'; // Display the calculated result.
    std::cout << "Is palindrome: " << isNumericPalindrome(palindromeInput) << '\n';
    return 0;
}
