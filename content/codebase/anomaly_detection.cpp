#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "AnomalyDetection.c"

void writeData(std::string &filePath, double *outX,
               double *outY, int fingerPrintSize, bool append = true)
{
    std::ofstream file;
    if (append)
    {
        file.open(filePath, std::ios_base::app);
    }
    else
    {
        file.open(filePath);
    }

    if (!file.is_open())
    {
        std::cerr << "Error: Could not open file at path: " << filePath << std::endl;
        return;
    }

    file.precision(15);
    file << "---NEW-FINGERPRINT-START---\n";
    for (int k = 0; k < fingerPrintSize; k++)
    {
        file << outX[k] << "," << outY[k] << '\n';
    }
    file.close();
}

int main(int argc, char *argv[])
{
    std::cout << "Real time anomaly detection...." << std::endl;
    if (argc < 4)
    {
        std::cerr << "Faulty usage please pass parameter as followed: anomaly_detection <dimensions> <windowSize> <inputName>" << std::endl;
        return 1;
    }

    // number of embedding dimensions
    int dimensions = std::stoi(argv[1]);
    // length of the sliding window buffer
    int windowSize = std::stoi(argv[2]);
    std::string fileInput = argv[3];

    // The data which will be plotted has to be in an Data folder in the same subdirectory as where the script is called.
    std::string absolutePath = "data/" + fileInput + ".csv";
    std::string line;

    int fingerPrintSize = windowSize - dimensions + 1;

    // last W samples of the stream
    double *slidingWindow = new double[windowSize]();
    // embedding vector of length d (centered after each update)
    double *tde = new double[dimensions]();
    // mean vector on all embedding vectors currently in the window
    double *runningMean = new double[dimensions]();
    // dxd scatter matrix of the current window
    double *runningScatter = new double[(size_t)dimensions * dimensions]();
    // first principal component (direction of largest variance)
    double *principalComponent1 = new double[dimensions]();
    // second principal component (orthogonal to the first principal component)
    double *principalComponent2 = new double[dimensions]();
    // x coordinates of the fingerprint
    double *outX = new double[fingerPrintSize]();
    // y coordinates of the fingerprint
    double *outY = new double[fingerPrintSize]();

    // starting the subspace iteration with the first two unit vectors
    principalComponent1[0] = 1.0;
    principalComponent2[1] = 1.0;

    std::string outputPath = "output/output.txt";
    bool append = false;

    std::ifstream dataStream(absolutePath);
    if (!dataStream.is_open())
    {
        std::cout << "Error could not open file!\n";
        return -1;
    }

    while (std::getline(dataStream, line))
    {
        double value = std::stod(line);

        int updatePca = updateStreamingPca(value, tde, slidingWindow, runningMean, runningScatter, principalComponent1,
                               principalComponent2, windowSize, dimensions,
                               outX, outY);
        if (updatePca == 0)
        {
            writeData(outputPath, outX, outY, fingerPrintSize, append);
            append = true;
        }
    }

    delete[] slidingWindow;
    delete[] tde;
    delete[] runningMean;
    delete[] runningScatter;
    delete[] principalComponent1;
    delete[] principalComponent2;
    delete[] outX;
    delete[] outY;
    return 0;
}