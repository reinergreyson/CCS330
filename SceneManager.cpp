///////////////////////////////////////////////////////////////////////////////
// scenemanager.cpp
// ============
// manage the preparing and rendering of 3D scenes - textures, materials, lighting
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//	Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
///////////////////////////////////////////////////////////////////////////////

#include "SceneManager.h"

#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#endif

#include <glm/gtx/transform.hpp>

// declaration of global variables
namespace
{
	const char* g_ModelName = "model";
	const char* g_ColorValueName = "objectColor";
	const char* g_TextureValueName = "objectTexture";
	const char* g_UseTextureName = "bUseTexture";
	const char* g_UseLightingName = "bUseLighting";
}

/***********************************************************
 *  SceneManager()
 *
 *  The constructor for the class
 ***********************************************************/
SceneManager::SceneManager(ShaderManager *pShaderManager)
{
	m_pShaderManager = pShaderManager;
	m_basicMeshes = new ShapeMeshes();
}

/***********************************************************
 *  ~SceneManager()
 *
 *  The destructor for the class
 ***********************************************************/
SceneManager::~SceneManager()
{
	m_pShaderManager = NULL;
	delete m_basicMeshes;
	m_basicMeshes = NULL;
}

/***********************************************************
 *  CreateGLTexture()
 *
 *  This method is used for loading textures from image files,
 *  configuring the texture mapping parameters in OpenGL,
 *  generating the mipmaps, and loading the read texture into
 *  the next available texture slot in memory.
 ***********************************************************/
bool SceneManager::CreateGLTexture(const char* filename, std::string tag)
{
	int width = 0;
	int height = 0;
	int colorChannels = 0;
	GLuint textureID = 0;

	// indicate to always flip images vertically when loaded
	stbi_set_flip_vertically_on_load(true);

	// try to parse the image data from the specified image file
	unsigned char* image = stbi_load(
		filename,
		&width,
		&height,
		&colorChannels,
		0);

	// if the image was successfully read from the image file
	if (image)
	{
		std::cout << "Successfully loaded image:" << filename << ", width:" << width << ", height:" << height << ", channels:" << colorChannels << std::endl;

		glGenTextures(1, &textureID);
		glBindTexture(GL_TEXTURE_2D, textureID);

		// set the texture wrapping parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		// set texture filtering parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		// if the loaded image is in RGB format
		if (colorChannels == 3)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
		// if the loaded image is in RGBA format - it supports transparency
		else if (colorChannels == 4)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
		else
		{
			std::cout << "Not implemented to handle image with " << colorChannels << " channels" << std::endl;
			return false;
		}

		// generate the texture mipmaps for mapping textures to lower resolutions
		glGenerateMipmap(GL_TEXTURE_2D);

		// free the image data from local memory
		stbi_image_free(image);
		glBindTexture(GL_TEXTURE_2D, 0); // Unbind the texture

		// register the loaded texture and associate it with the special tag string
		m_textureIDs[m_loadedTextures].ID = textureID;
		m_textureIDs[m_loadedTextures].tag = tag;
		m_loadedTextures++;

		return true;
	}

	std::cout << "Could not load image:" << filename << std::endl;

	// Error loading the image
	return false;
}

/***********************************************************
 *  BindGLTextures()
 *
 *  This method is used for binding the loaded textures to
 *  OpenGL texture memory slots.  There are up to 16 slots.
 ***********************************************************/
void SceneManager::BindGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		// bind textures on corresponding texture units
		glActiveTexture(GL_TEXTURE0 + i);
		glBindTexture(GL_TEXTURE_2D, m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  DestroyGLTextures()
 *
 *  This method is used for freeing the memory in all the
 *  used texture memory slots.
 ***********************************************************/
void SceneManager::DestroyGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		glGenTextures(1, &m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  FindTextureID()
 *
 *  This method is used for getting an ID for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureID(std::string tag)
{
	int textureID = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureID = m_textureIDs[index].ID;
			bFound = true;
		}
		else
			index++;
	}

	return(textureID);
}

/***********************************************************
 *  FindTextureSlot()
 *
 *  This method is used for getting a slot index for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureSlot(std::string tag)
{
	int textureSlot = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureSlot = index;
			bFound = true;
		}
		else
			index++;
	}

	return(textureSlot);
}

/***********************************************************
 *  FindMaterial()
 *
 *  This method is used for getting a material from the previously
 *  defined materials list that is associated with the passed in tag.
 ***********************************************************/
bool SceneManager::FindMaterial(std::string tag, OBJECT_MATERIAL& material)
{
	if (m_objectMaterials.size() == 0)
	{
		return(false);
	}

	int index = 0;
	bool bFound = false;
	while ((index < m_objectMaterials.size()) && (bFound == false))
	{
		if (m_objectMaterials[index].tag.compare(tag) == 0)
		{
			bFound = true;
			material.diffuseColor = m_objectMaterials[index].diffuseColor;
			material.specularColor = m_objectMaterials[index].specularColor;
			material.shininess = m_objectMaterials[index].shininess;
		}
		else
		{
			index++;
		}
	}

	return(true);
}

/***********************************************************
 *  SetTransformations()
 *
 *  This method is used for setting the transform buffer
 *  using the passed in transformation values.
 ***********************************************************/
void SceneManager::SetTransformations(
	glm::vec3 scaleXYZ,
	float XrotationDegrees,
	float YrotationDegrees,
	float ZrotationDegrees,
	glm::vec3 positionXYZ)
{
	// variables for this method
	glm::mat4 modelView;
	glm::mat4 scale;
	glm::mat4 rotationX;
	glm::mat4 rotationY;
	glm::mat4 rotationZ;
	glm::mat4 translation;

	// set the scale value in the transform buffer
	scale = glm::scale(scaleXYZ);
	// set the rotation values in the transform buffer
	rotationX = glm::rotate(glm::radians(XrotationDegrees), glm::vec3(1.0f, 0.0f, 0.0f));
	rotationY = glm::rotate(glm::radians(YrotationDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
	rotationZ = glm::rotate(glm::radians(ZrotationDegrees), glm::vec3(0.0f, 0.0f, 1.0f));
	// set the translation value in the transform buffer
	translation = glm::translate(positionXYZ);

	modelView = translation * rotationZ * rotationY * rotationX * scale;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setMat4Value(g_ModelName, modelView);
	}
}

/***********************************************************
 *  SetShaderColor()
 *
 *  This method is used for setting the passed in color
 *  into the shader for the next draw command
 ***********************************************************/
void SceneManager::SetShaderColor(
	float redColorValue,
	float greenColorValue,
	float blueColorValue,
	float alphaValue)
{
	// variables for this method
	glm::vec4 currentColor;

	currentColor.r = redColorValue;
	currentColor.g = greenColorValue;
	currentColor.b = blueColorValue;
	currentColor.a = alphaValue;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, false);
		m_pShaderManager->setVec4Value(g_ColorValueName, currentColor);
	}
}

/***********************************************************
 *  SetShaderTexture()
 *
 *  This method is used for setting the texture data
 *  associated with the passed in ID into the shader.
 ***********************************************************/
void SceneManager::SetShaderTexture(
	std::string textureTag)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, true);

		int textureID = -1;
		textureID = FindTextureSlot(textureTag);
		m_pShaderManager->setSampler2DValue(g_TextureValueName, textureID);
	}
}

/***********************************************************
 *  SetTextureUVScale()
 *
 *  This method is used for setting the texture UV scale
 *  values into the shader.
 ***********************************************************/
void SceneManager::SetTextureUVScale(float u, float v)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setVec2Value("UVscale", glm::vec2(u, v));
	}
}

/***********************************************************
 *  SetShaderMaterial()
 *
 *  This method is used for passing the material values
 *  into the shader.
 ***********************************************************/
void SceneManager::SetShaderMaterial(
	std::string materialTag)
{
	if (m_objectMaterials.size() > 0)
	{
		OBJECT_MATERIAL material;
		bool bReturn = false;

		bReturn = FindMaterial(materialTag, material);
		if (bReturn == true)
		{
			m_pShaderManager->setVec3Value("material.diffuseColor", material.diffuseColor);
			m_pShaderManager->setVec3Value("material.specularColor", material.specularColor);
			m_pShaderManager->setFloatValue("material.shininess", material.shininess);
		}
	}
}

/**************************************************************/
/*** Area I can Modify the code in the methods BELOW for  ***/
/*** preparing and rendering their own 3D replicated scenes.***/
/**************************************************************/

/***********************************************************
 *  PrepareScene()
 ***********************************************************/
void SceneManager::PrepareScene()
{
	// Load base meshes
	m_basicMeshes->LoadPlaneMesh();
	m_basicMeshes->LoadCylinderMesh();
	m_basicMeshes->LoadConeMesh();
	m_basicMeshes->LoadBoxMesh();

	// =========================
	// TEXTURES (REQUIRED)
	// =========================
	CreateGLTexture("textures/wood.jpg", "wood");
	CreateGLTexture("textures/paper.jpg", "paper");
	CreateGLTexture("textures/ceramic.jpg", "ceramic");
	CreateGLTexture("textures/metal.jpg", "metal");

	// =========================
	// ENABLE LIGHTING
	// =========================
	m_pShaderManager->setBoolValue("bUseLighting", true);

	// =========================
	// MATERIALS (REALISTIC)
	// =========================

	OBJECT_MATERIAL woodMaterial;
	woodMaterial.diffuseColor = glm::vec3(0.7f, 0.5f, 0.3f);
	woodMaterial.specularColor = glm::vec3(0.2f, 0.2f, 0.2f);
	woodMaterial.shininess = 2.0f;
	woodMaterial.tag = "woodMat";
	m_objectMaterials.push_back(woodMaterial);

	OBJECT_MATERIAL metalMaterial;
	metalMaterial.diffuseColor = glm::vec3(0.7f, 0.7f, 0.7f);
	metalMaterial.specularColor = glm::vec3(1.0f, 1.0f, 1.0f);
	metalMaterial.shininess = 10.0f;
	metalMaterial.tag = "metalMat";
	m_objectMaterials.push_back(metalMaterial);

	OBJECT_MATERIAL paperMaterial;
	paperMaterial.diffuseColor = glm::vec3(0.9f, 0.9f, 0.9f);
	paperMaterial.specularColor = glm::vec3(0.1f, 0.1f, 0.1f);
	paperMaterial.shininess = 1.0f;
	paperMaterial.tag = "paperMat";
	m_objectMaterials.push_back(paperMaterial);

	OBJECT_MATERIAL ceramicMaterial;
	ceramicMaterial.diffuseColor = glm::vec3(0.9f, 0.9f, 0.9f);
	ceramicMaterial.specularColor = glm::vec3(0.6f, 0.6f, 0.6f);
	ceramicMaterial.shininess = 6.0f;
	ceramicMaterial.tag = "ceramicMat";
	m_objectMaterials.push_back(ceramicMaterial);

	// =========================
	// LIGHTING SETUP
	// =========================

	// Directional Light
	m_pShaderManager->setVec3Value("directionalLight.direction", -0.5f, -1.0f, -0.3f);
	m_pShaderManager->setVec3Value("directionalLight.ambient", 0.25f, 0.25f, 0.3f);
	m_pShaderManager->setVec3Value("directionalLight.diffuse", 0.8f, 0.8f, 0.75f);
	m_pShaderManager->setVec3Value("directionalLight.specular", 0.9f, 0.9f, 0.9f);
	m_pShaderManager->setBoolValue("directionalLight.bActive", true);

	// Point Light (fill light)
	m_pShaderManager->setVec3Value("pointLights[0].position", -1.5f, 3.0f, 1.0f);
	m_pShaderManager->setVec3Value("pointLights[0].ambient", 0.15f, 0.15f, 0.2f);
	m_pShaderManager->setVec3Value("pointLights[0].diffuse", 0.5f, 0.5f, 0.6f);
	m_pShaderManager->setVec3Value("pointLights[0].specular", 0.7f, 0.7f, 0.7f);
	m_pShaderManager->setBoolValue("pointLights[0].bActive", true);
	// =========================

	// SPOTLIGHT (Lamp Head)
// =========================

// Position matches lamp head location
	m_pShaderManager->setVec3Value("spotLight.position", -1.2f, 2.2f, 0.0f);

	// Direction pointing downward toward desk
	m_pShaderManager->setVec3Value("spotLight.direction", 0.0f, -1.0f, 0.0f);

	// Spotlight cone angles (in radians)
	m_pShaderManager->setFloatValue("spotLight.cutOff", glm::cos(glm::radians(12.5f)));
	m_pShaderManager->setFloatValue("spotLight.outerCutOff", glm::cos(glm::radians(17.5f)));

	// Attenuation (distance falloff)
	m_pShaderManager->setFloatValue("spotLight.constant", 1.0f);
	m_pShaderManager->setFloatValue("spotLight.linear", 0.09f);
	m_pShaderManager->setFloatValue("spotLight.quadratic", 0.032f);

	// Light color (slightly warm lamp light)
	m_pShaderManager->setVec3Value("spotLight.ambient", 0.2f, 0.2f, 0.18f);
	m_pShaderManager->setVec3Value("spotLight.diffuse", 1.0f, 0.95f, 0.8f);
	m_pShaderManager->setVec3Value("spotLight.specular", 1.0f, 1.0f, 1.0f);

	m_pShaderManager->setBoolValue("spotLight.bActive", true);
}


/***********************************************************
 *  RenderDesk()
 ***********************************************************/
void SceneManager::RenderDesk()
{
	glm::vec3 scaleXYZ = glm::vec3(20.0f, 0.01f, 10.0f);
	glm::vec3 positionXYZ = glm::vec3(0.0f, 0.0f, 0.0f);

	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderMaterial("woodMat");
	SetShaderTexture("wood");
	SetTextureUVScale(6.0f, 6.0f);
	m_basicMeshes->DrawPlaneMesh();
}


/***********************************************************
 *  RenderLamp()
 ***********************************************************/
void SceneManager::RenderLamp()
{
	glm::vec3 scaleXYZ;
	glm::vec3 positionXYZ;

	// Base
	scaleXYZ = glm::vec3(0.8f, 0.2f, 0.8f);
	positionXYZ = glm::vec3(-3.0f, 0.15f, 0.0f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderMaterial("metalMat");
	SetShaderTexture("metal");
	m_basicMeshes->DrawCylinderMesh();

	// Vertical Arm
	scaleXYZ = glm::vec3(0.2f, 2.5f, 0.2f);
	positionXYZ = glm::vec3(-3.0f, 1.5f, 0.0f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	m_basicMeshes->DrawCylinderMesh();

	// Horizontal Arm
	scaleXYZ = glm::vec3(0.2f, 2.0f, 0.2f);
	positionXYZ = glm::vec3(-2.0f, 2.5f, 0.0f);
	SetTransformations(scaleXYZ, 0, 0, 90.0f, positionXYZ);
	m_basicMeshes->DrawCylinderMesh();

	// Head
	scaleXYZ = glm::vec3(0.6f, 0.8f, 0.6f);
	positionXYZ = glm::vec3(-1.2f, 2.2f, 0.0f);
	SetTransformations(scaleXYZ, -45.0f, 0, 0, positionXYZ);
	m_basicMeshes->DrawConeMesh();
}


/***********************************************************
 *  RenderNotebook()
 ***********************************************************/
void SceneManager::RenderNotebook()
{
	glm::vec3 scaleXYZ = glm::vec3(3.0f, 0.2f, 2.0f);
	glm::vec3 positionXYZ = glm::vec3(2.0f, 0.1f, 0.0f);

	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderMaterial("paperMat");
	SetShaderTexture("paper");
	SetTextureUVScale(1.0f, 1.0f);
	m_basicMeshes->DrawBoxMesh();
}


/***********************************************************
 *  RenderMug()
 ***********************************************************/
void SceneManager::RenderMug()
{
	glm::vec3 scaleXYZ = glm::vec3(0.5f, 1.0f, 0.5f);
	glm::vec3 positionXYZ = glm::vec3(1.0f, 0.5f, -2.0f);

	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderMaterial("ceramicMat");
	SetShaderTexture("ceramic");
	SetTextureUVScale(1.0f, 1.0f);
	m_basicMeshes->DrawCylinderMesh();
}


/***********************************************************
 *  RenderScene()
 ***********************************************************/
void SceneManager::RenderScene()
{
	RenderDesk();
	RenderLamp();
	RenderNotebook();
	RenderMug();

	BindGLTextures();
}