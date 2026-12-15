#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

#include <fftw3/fftw3.h>
#include <stb/stb_image_write.h>

#include <Scene.h>

const int SIZE = 1000;

void saveImage(std::string name, const std::vector<unsigned char>& image, int n)
{
    stbi_write_png(name.c_str(), n, n, 3, image.data(), n * 3);
}

// bonus
std::vector<double> computeFFT(const std::vector<unsigned char>& image, int n)
{
    int cols = n / 2 + 1;
    std::vector<double> in(n * n);
    for (int i = 0; i < n * n; i++)
        in[i] = image[i * 3] / 255.0;

    fftw_complex* out = (fftw_complex*)fftw_malloc(sizeof(fftw_complex) * n * cols);
    fftw_plan plan = fftw_plan_dft_r2c_2d(n, n, in.data(), out, FFTW_ESTIMATE);
    fftw_execute(plan);

    std::vector<double> mag(n * cols);
    for (int i = 0; i < n * cols; i++)
        mag[i] = sqrt(out[i][0] * out[i][0] + out[i][1] * out[i][1]) / (n * n);

    fftw_destroy_plan(plan);
    fftw_free(out);
    return mag;
}

int findMaxFrequency(const std::vector<double>& mag, int n)
{
    int cols = n / 2 + 1;
    double peak = 0;
    for (int i = 1; i < n * cols; i++)
        peak = std::max(peak, mag[i]);

    int maxFreq = 0;
    for (int i = 0; i < n; i++)
    {
        for (int j = 0; j < cols; j++)
        {
            if (mag[i * cols + j] > 0.1 * peak)
                maxFreq = std::max(maxFreq, std::max(std::min(i, n - i), j));
        }
    }
    return maxFreq;
}

void bonus()
{
    scaleParameter = 0.25f;
    Scene scene("res/scenes/checkerboard.txt");

    std::vector<unsigned char> image = scene.Render(SIZE, SIZE);
    saveImage("checkerboard.png", image, SIZE);
    std::vector<double> mag = computeFFT(image, SIZE);

    int maxFreq = findMaxFrequency(mag, SIZE);
    int rate = 2 * maxFreq + 2;

    std::vector<unsigned char> sampled = scene.Render(rate, rate);
    saveImage("checkerboard_sampled.png", sampled, rate);
    std::vector<double> sampledMag = computeFFT(sampled, rate);

    double diff = 0;
    for (int i = 0; i <= maxFreq; i++)
    {
        for (int j = 0; j <= maxFreq; j++)
            diff += std::abs(mag[i * (SIZE / 2 + 1) + j] - sampledMag[i * (rate / 2 + 1) + j]);
    }
    diff /= (maxFreq + 1) * (maxFreq + 1);

    std::cout << "max frequency: " << maxFreq << std::endl;
    std::cout << "sampling rate: " << rate << std::endl;
    std::cout << "max frequency after sampling: " << findMaxFrequency(sampledMag, rate) << std::endl;
    std::cout << "average difference: " << diff << std::endl;
}

int main(int argc, char* argv[])
{
    std::vector<std::string> names = { "scene1", "scene2", "scene21", "scene3", "scene4",
                                       "scene41", "scene5", "scene51", "scene6" };

    for (std::string name : names)
    {
        Scene scene("res/scenes/" + name + ".txt");
        saveImage(name + ".png", scene.Render(SIZE, SIZE), SIZE);
    }

    bonus();
    return 0;
}
