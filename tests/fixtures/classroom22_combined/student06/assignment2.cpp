#include <iostream>

void sortSmallValues(int dataValues[], int elementCount) // Keep this intermediate step explicit.
{
    if (elementCount < 0) // Check this case before continuing.
    {
        return; // Keep this intermediate step explicit.
    }
    if (elementCount > 14) // Check this case before continuing.
    {
        elementCount = 14; // Update the intermediate value.
    }
    for (int startPosition = 0; startPosition < elementCount - 1; ++startPosition) // Continue the calculation until the stopping condition.
    {
        int bestPosition = startPosition; // Update the intermediate value.
        int candidatePosition = startPosition + 1; // Update the intermediate value.
        while (candidatePosition < elementCount) // Continue the calculation until the stopping condition.
        {
            if (dataValues[candidatePosition] < dataValues[bestPosition]) // Check this case before continuing.
            {
                bestPosition = candidatePosition; // Update the intermediate value.
            }
            ++candidatePosition; // Keep this intermediate step explicit.
        }
        int savedValue = dataValues[bestPosition]; // Update the intermediate value.
        dataValues[bestPosition] = dataValues[startPosition]; // Update the intermediate value.
        dataValues[startPosition] = savedValue; // Update the intermediate value.
    }
}

int findSortedPosition(const int dataValues[], int elementCount, int targetValue)
{
    if (elementCount < 1)
    {
        return -1;
    }

    int searchCount = elementCount > 16 ? 16 : elementCount;
    int stepSize = 1;

    // Find a power of two covering the search range.
    while (stepSize < searchCount)
    {
        stepSize *= 2;
    }

    int currentPosition = -1;

    // Reduce the search step by a factor of two.
    for (; stepSize > 0; stepSize /= 2)
    {
        int nextPosition = currentPosition + stepSize;

        if (nextPosition < searchCount &&
            dataValues[nextPosition] < targetValue)
        {
            currentPosition = nextPosition;
        }
    }

    int resultPosition = currentPosition + 1;

    if (resultPosition < searchCount &&
        dataValues[resultPosition] == targetValue)
    {
        return resultPosition;
    }

    return -1;
}

int main()
{
    std::cout << "Student 06 - assignment 2\n";
    const int elementCount = 6;
    int dataValues[elementCount] = {};
    std::cout << "Enter six integers: ";
    for (int inputIndex = 0; inputIndex < elementCount; ++inputIndex)
    {
        if (!(std::cin >> dataValues[inputIndex]))
        {
            std::cerr << "Could not read the array\n";
            return 1;
        }
    }
    int searchValue = 0;
    std::cout << "Enter the value to search for: ";
    if (!(std::cin >> searchValue))
    {
        std::cerr << "Invalid search target\n";
        return 1;
    }
    sortSmallValues(dataValues, elementCount);
    std::cout << "Sorted values: ";
    for (int outputIndex = 0; outputIndex < elementCount; ++outputIndex)
    {
        std::cout << dataValues[outputIndex] << ' ';
    }
    std::cout << '\n';
    std::cout << "Search index: " << findSortedPosition(dataValues, elementCount, searchValue) << '\n';
    return 0;
}
