#pragma once
#include <Siv3D.hpp>

void FastGuidedFilter()
{
	constexpr int FILTER_SIZE = 10;
	constexpr int FILTER_NUM = (FILTER_SIZE * 2 + 1) * (FILTER_SIZE * 2 + 1);

	constexpr double EPSILON = 1e-4 * 5;

	int scale = 2;

	Image image{ U"./ex_01.jpeg" };

	auto Makeimage = [&]()
		{
			Stopwatch stopwatch;
			stopwatch.start();

			auto MakeSubSampleImage = [](int s, const Image& src)
				{
					Vec2 size = src.size() / s;
					Image result = Image{ static_cast<size_t>(size.x), static_cast<size_t>(size.y) };

					for (int w = 0; w < result.width(); w++)
					{
						for (int h = 0; h < result.height(); h++)
						{
							Point pos = { w,h };
							pos.x = Floor((pos.x + 0.5) * s);
							pos.y = Floor((pos.y + 0.5) * s);
							pos.x = Clamp(pos.x, 0, src.size().x);
							pos.y = Clamp(pos.y, 0, src.size().y);
							result[h][w] = src[pos.y][pos.x];
						}
					}

					return result;
				};

			auto MakeUpSampleData = [&](int s, int width, int height, const Array<Array<double>>& src)
				{
					Vec2 size = Vec2{ width, height };
					Array<Array<double>> result(size.y, Array<double>(size.x, 0.0));

					for (int w = 0; w < size.x; w++)
					{
						for (int h = 0; h < size.y; h++)
						{
							Point pos = { w,h };
							pos.x = Floor((pos.x + 0.5) / s);
							pos.y = Floor((pos.y + 0.5) / s);
							pos.x = Clamp(pos.x, 0, static_cast<int>(src[0].size()) - 1);
							pos.y = Clamp(pos.y, 0, static_cast<int>(src.size()) - 1);
							result[h][w] = src[pos.y][pos.x];
						}
					}

					return result;
				};

			auto result = MakeSubSampleImage(scale, image);
			int WIDTH = result.width(), HEIGHT = result.height();

			auto CalculateMean = [&](const int w, const int h, const Array<Array<double>>& data)
				{
					double mean = 0.0;
					for (int fw = -FILTER_SIZE; fw <= FILTER_SIZE; fw++)
					{
						for (int fh = -FILTER_SIZE; fh <= FILTER_SIZE; fh++)
						{
							int cw = Clamp(w + fw, 0, WIDTH - 1);
							int ch = Clamp(h + fh, 0, HEIGHT - 1);

							mean += data[ch][cw];
						}
					}

					return mean / FILTER_NUM;
				};

			auto CalculateRMS = [&](const int w, const int h, const Array<Array<double>>& data)
				{
					double mean = 0.0;
					for (int fw = -FILTER_SIZE; fw <= FILTER_SIZE; fw++)
					{
						for (int fh = -FILTER_SIZE; fh <= FILTER_SIZE; fh++)
						{
							int cw = Clamp(w + fw, 0, WIDTH - 1);
							int ch = Clamp(h + fh, 0, HEIGHT - 1);

							mean += data[ch][cw] * data[ch][cw];
						}
					}

					return mean / FILTER_NUM;
				};

			auto CalculateMul = [&](const int w, const int h, const Array<Array<double>>& a, const Array<Array<double>>& b)
				{
					double mean = 0.0;
					for (int fw = -FILTER_SIZE; fw <= FILTER_SIZE; fw++)
					{
						for (int fh = -FILTER_SIZE; fh <= FILTER_SIZE; fh++)
						{
							int cw = Clamp(w + fw, 0, WIDTH - 1);
							int ch = Clamp(h + fh, 0, HEIGHT - 1);

							mean += a[ch][cw] * b[ch][cw];
						}
					}

					return mean / FILTER_NUM;
				};

			Array<Array<double>> I(HEIGHT, Array<double>(WIDTH, 0.0));

			for (int w = 0; w < WIDTH; w++)
			{
				for (int h = 0; h < HEIGHT; h++)
				{
					I[h][w] = result[h][w].grayscale();
				}
			}

			auto p = I, a = I, b = I;

			for (int w = 0; w < WIDTH; w++)
			{
				for (int h = 0; h < HEIGHT; h++)
				{
					double meanI = CalculateMean(w, h, I);
					double meanP = CalculateMean(w, h, p);

					double var = CalculateRMS(w, h, I) - meanI * meanI;
					double cov = CalculateMul(w, h, I, p) - meanI * meanP;

					double a_denominator = cov;
					double a_numerator = var + EPSILON;

					a[h][w] = a_denominator / a_numerator;
					b[h][w] = meanP - a[h][w] * meanI;
				}
			}

			result = image;
			WIDTH = image.width(), HEIGHT = image.height();
			a = MakeUpSampleData(scale, WIDTH, HEIGHT, a);
			b = MakeUpSampleData(scale, WIDTH, HEIGHT, b);

			for (int w = 0; w < WIDTH; w++)
			{
				for (int h = 0; h < HEIGHT; h++)
				{
					double aMean = CalculateMean(w, h, a);
					double bMean = CalculateMean(w, h, b);

					double q = aMean * image[h][w].grayscale() + bMean;

					result[h][w] = ColorF(Vec3::One() * q, 1.0);
				}
			}

			ClearPrint();
			Print << U"Down: 1/" << Format(scale);
			Print << U"Time: " << stopwatch.ms();

			return result;
		};


	Image result = Makeimage();
	image.grayscale();

	bool isDefault = false;
	DynamicTexture texture{ image };

	while (System::Update())
	{
		if (KeySpace.down())
		{
			isDefault = !isDefault;
			const Image& v = isDefault ? image : result;
			texture.fill(v);
		}

		texture.draw();

		if (Key1.down())
		{
			scale = scale >> 1;
			result = Makeimage();
		}
		else if (Key2.down())
		{
			scale = scale << 1;
			result = Makeimage();
		}
	}
}
