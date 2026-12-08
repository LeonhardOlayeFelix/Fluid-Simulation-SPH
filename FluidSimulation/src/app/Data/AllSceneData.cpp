#include "AllSceneData.h"

AllSceneData::AllSceneData()
{
	m_SceneData2D = std::make_shared<SceneData2D>();
	m_SceneData3D = std::make_shared<SceneData3D>();
}

std::shared_ptr<SceneData3D> AllSceneData::Get3D() const
{
	return m_SceneData3D;
}

std::shared_ptr<SceneData2D> AllSceneData::Get2D() const
{
	return m_SceneData2D;
}
