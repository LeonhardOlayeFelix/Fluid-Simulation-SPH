#pragma once

#include <memory>
#include "2D/SceneData2D.h"
#include "3D/SceneData3D.h"

struct AllSceneData{

	std::shared_ptr<SceneData3D> m_SceneData3D;
	std::shared_ptr<SceneData2D> m_SceneData2D;

	AllSceneData();

	std::shared_ptr<SceneData3D> Get3D() const;
	std::shared_ptr<SceneData2D> Get2D() const;

};
