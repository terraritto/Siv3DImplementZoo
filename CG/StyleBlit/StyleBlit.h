#pragma once
#include <Siv3D.hpp>

void StyleBlit()
{
	const Model bunny{ U"bunny.obj" };

	const ColorF backgroundColor = ColorF{ 0.4, 0.6, 0.8 }.removeSRGBCurve().setA(0.0);
	const MSRenderTexture renderTexture{ Scene::Size(), TextureFormat::R8G8B8A8_Unorm_SRGB, HasDepth::Yes };
	DynamicTexture dynamicTexture{ Scene::Size() };

	Image GT{ Scene::Size() }, GS{ U"example/normals.png" }, CS{ U"example/cs.png" };

	const PixelShader psNormal = HLSL{ U"example/shader/hlsl/styleblit_normal.hlsl", U"PS" };

	DebugCamera3D camera{ renderTexture.size(), 30_deg, Vec3{ 0.0, 0.35, -0.4 } };

	enum class State { GT, GS, CS, CT, Cluster };
	bool isUpdate = true;
	State state = State::GT;

	bool isCluster = false;

	auto DrawModel = [&]()
		{
			// 描画
			{
				Graphics3D::SetCameraTransform(camera);

				const ScopedCustomShader3D shader{ psNormal };
				const ScopedRenderTarget3D target{ renderTexture.clear(backgroundColor) };

				bunny.draw();
			}

			// Imageに書き込み
			{
				Graphics3D::Flush();
				renderTexture.resolve();
				renderTexture.readAsImage(GT);
			}

			dynamicTexture = DynamicTexture{ GT };
		};

	auto DrawGS = [&]()
		{
			dynamicTexture = DynamicTexture{ GS };
		};

	auto DrawCS = [&]()
		{
			dynamicTexture = DynamicTexture{ CS };
		};

	double t = 0.5;

	auto DrawCT = [&]()
		{
			Image result{ Scene::Size(), Palette::Black };

			for (int ct_w = 0; ct_w < result.width(); ct_w++)
			{
				for (int ct_h = 0; ct_h < result.height(); ct_h++)
				{
					// 除外条件
					if (GT[ct_h][ct_w].a <= 0) { continue; }
					if (result[ct_h][ct_w].grayscale() > 0.0) { continue; }

					// GTをサンプル
					auto gt = Vec3{ GT[ct_h][ct_w].r,GT[ct_h][ct_w].g, GT[ct_h][ct_w].b } / 255.0;

					// 最小の位置を探索
					// GTと近いGSを見つける
					double uMin = 1e+10;
					Point u = Point::Zero();
					for (int gs_w = 0; gs_w < GS.width(); gs_w++)
					{
						for (int gs_h = 0; gs_h < GS.width(); gs_h++)
						{
							auto gs = Vec3{ GS[gs_h][gs_w].r,GS[gs_h][gs_w].g, GS[gs_h][gs_w].b } / 255.0;
							double l = (gs-gt).length();
							if (l <= uMin) { uMin = l; u = { gs_w, gs_h }; }
						}
					}

					Color color = RandomColorF();
					for (int cs_w = 0; cs_w < CS.width(); cs_w++)
					{
						for (int cs_h = 0; cs_h < CS.height(); cs_h++)
						{
							Point p = { ct_w, ct_h }, q = { cs_w, cs_h };
							Point s = p + (q - u);
							s.x = Clamp(s.x, 0, GT.width()-1);
							s.y = Clamp(s.y, 0, GT.height()-1);
							if (result[s.y][s.x].grayscale() > 0.0) { continue; } // 既に探索済みなら何もしない
							if (GT[s.y][s.x].a <= 0) { continue; }

							// 値が近い場合は更新
							auto gts = Vec3{ GT[s.y][s.x].r,GT[s.y][s.x].g, GT[s.y][s.x].b } / 255.0;
							auto gsq = Vec3{ GS[q.y][q.x].r,GS[q.y][q.x].g, GS[q.y][q.x].b } / 255.0;
							if ((gts - gsq).length() < t)
							{
								result[s.y][s.x] = isCluster ? color : CS[q.y][q.x];
							}
						}
					}
				}
			}

			dynamicTexture = DynamicTexture{ result };
		};

	while (System::Update())
	{
		camera.update(2.0);

		// 3D
		if (isUpdate)
		{
			switch (state)
			{
			case State::GT: DrawModel(); break;
			case State::GS: DrawGS(); break;
			case State::CS: DrawCS(); break;
			case State::CT:
			case State::Cluster:
				DrawCT(); break;
			}

			isUpdate = false;
		}

		if (Key1.down()) { isUpdate = true; state = State::GT; }
		else if (Key2.down()) { isUpdate = true; state = State::GS; }
		else if (Key3.down()) { isUpdate = true; state = State::CS; }
		else if (Key4.down()) { isUpdate = true; isCluster = false; state = State::CT; }
		else if (Key5.down()) { isUpdate = true; isCluster = true; state = State::Cluster; }

		dynamicTexture.draw();
	}
}
