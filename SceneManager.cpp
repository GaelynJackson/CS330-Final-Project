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
	//I added this so I could use a texture overlay
	const char* g_TextureOverlayValueName = "overlayTexture";
	const char* g_UseTextureName = "bUseTexture";
	const char* g_UseLightingName = "bUseLighting";
	//I added this so I could use a texture overlay
	const char* g_UseTextureOverlayName = "bUseTextureOverlay";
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
	m_loadedTextures = 0;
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

void SceneManager::SetShaderTextureOverlay(std::string textureTag)
{
	//I copied the code from OpenGLSample from week 1 
	if (NULL != m_pShaderManager)
	{
		if (textureTag.size() > 0)
		{
			m_pShaderManager->setIntValue(g_UseTextureOverlayName, true);

			int textureID = -1;
			textureID = FindTextureSlot(textureTag);
			m_pShaderManager->setSampler2DValue(g_TextureOverlayValueName, textureID);
		}
		else
		{
			m_pShaderManager->setIntValue(g_UseTextureOverlayName, false);
		}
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
//I added this to help with my label overlays so that the label image I'm using does not wrap around the cone mesh
void SceneManager::SetOverlayUVScale(float u, float v)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setVec2Value("overlayUVScale", glm::vec2(u, v));
	}
}
void SceneManager::SetOverlayUVOffset(float u, float v)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setVec2Value("overlayUVOffset", glm::vec2(u, v));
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
/*** STUDENTS CAN MODIFY the code in the methods BELOW for  ***/
/*** preparing and rendering their own 3D replicated scenes.***/
/*** Please refer to the code in the OpenGL sample project  ***/
/*** for assistance.                                        ***/
/**************************************************************/
//I added the textures 
void SceneManager::LoadSceneTextures() {
	bool bReturn = false;
	
	//This is the texture for the base of the cat toy
	bReturn = CreateGLTexture(
		"textures/plastic_white_seamless.jpg", "cattoybase"
	);

	//This is the texture for the top of the cat toy
	bReturn = CreateGLTexture(
		"textures/plastic_orange_seamless.jpg", "cattoytop"
	);
	
	//This is an texture overlay to represent the lights and their labels on the cat toy
	bReturn = CreateGLTexture(
		"textures/Cat_Toy_LEDs.png", "cattoylights"
	);

	//This is the texture for the table top
	bReturn = CreateGLTexture(
		"textures/wood_knots_seamlessr.jpg", "tabletop"
	);

	//This is the texture for a wall
	bReturn = CreateGLTexture(
		"textures/bricks_red_seamless.jpg", "wall"
	);

	//This is the texture for the tennis ball
	bReturn = CreateGLTexture(
		"textures/tennis_ball.jpg", "ball"
	);

	//This is for the front of the grits box
	bReturn = CreateGLTexture(
		"textures/box1_front.jpg", "front1"
	);

	//This is for the back of the grits box
	bReturn = CreateGLTexture(
		"textures/box1_back.jpg", "back1"
	);

	//This is for the top of the grits box
	bReturn = CreateGLTexture(
		"textures/box1_top.jpg", "top"
	);

	//This is for the bottom of the grits box
	bReturn = CreateGLTexture(
		"textures/box1_bottom.jpg", "bottom"
	);

	//This is for the left side of the grits box
	bReturn = CreateGLTexture(
		"textures/box1_side1.jpg", "box1end1"
	);

	//This is for the right side of the grits box
	bReturn = CreateGLTexture(
		"textures/box1_side2.jpg", "box1end2"
	);

	//This is for the front, top, and bottom of the Christmas tree cakes box
	bReturn = CreateGLTexture(
		"textures/box_2_front.png", "front2"
	);

	//This is for the back of the Christmas tree cakes box
	bReturn = CreateGLTexture(
		"textures/box2_back.png", "back2"
	);


	//This is for the first end of the Christmas tree cakes box
	bReturn = CreateGLTexture(
		"textures/box2_end1.png", "box2end1"
	);

	//This is for the second end of the Christmas tree cakes box
	bReturn = CreateGLTexture(
		"textures/box2_end2.png", "box2end2"
	);

	//This is the pull tab lid for the soup cans
	bReturn = CreateGLTexture(
		"textures/soupcan_lid.png", "canlid"
	);

	//This is the bottom of the soup cans
	bReturn = CreateGLTexture(
		"textures/soupcan_bottom.png", "canbottom"
	);

	//This is for the metal around the rim of the soup can
	bReturn = CreateGLTexture(
		"textures/lightmetal_galvanized_seamless.jpg", "canmetal"
	);

	//This is the label for the bottom soup can
	bReturn = CreateGLTexture(
		"textures/soup1_label.jpg", "souplabel1"
	);

	//This is the label for the top soup can
	bReturn = CreateGLTexture(
		"textures/soup2_label.jpg", "souplabel2"
	);

	//This will help with binding the textures
	BindGLTextures();
}

//This is for DefineObjectMaterials()
	//This will help with settings for lights based on the material of the object
void SceneManager::DefineObjectMaterials()
{
	OBJECT_MATERIAL plasticMaterial; //This will be used on the plastic objects in the scene
	//The diffuse for plastic material
	plasticMaterial.diffuseColor = glm::vec3(1.0f, 1.0f, 1.0f);
	//The specular for plastic material
	plasticMaterial.specularColor = glm::vec3(0.5f, 0.5f, 0.5f);
	//This effects how shiny the material is
	plasticMaterial.shininess = 32.0f;
	plasticMaterial.tag = "plastic";

	//This adds plastic to the materials
	m_objectMaterials.push_back(plasticMaterial);

	//I did the same thing for the lights on the cat toy
	OBJECT_MATERIAL shinyplasticMaterial; //The lights are made of a more shiny plastic compared to the toy
	//The diffuse for shinyplastic material
	shinyplasticMaterial.diffuseColor = glm::vec3(0.8f, 0.05f, 0.05f);
	//The specular for shinyplastic material
	shinyplasticMaterial.specularColor = glm::vec3(0.5f, 0.5f, 0.5f);
	//This effects how shiny the material is
	shinyplasticMaterial.shininess = 65.0f;
	shinyplasticMaterial.tag = "shinyplastic";

	//This adds shinyplastic to the materials
	m_objectMaterials.push_back(shinyplasticMaterial);

	//I added the wood texture for the table top
	OBJECT_MATERIAL woodMaterial;
	//The diffuse for wood material
	woodMaterial.diffuseColor = glm::vec3(0.55f, 0.32f, 0.16f);
	//The specular for the wood material
	woodMaterial.specularColor = glm::vec3(0.55f, 0.32f, 0.16f);
	//This effects how shiny the material is
	woodMaterial.shininess = 12.0f;
	woodMaterial.tag = "wood";

	//This adds wood to the materials
	m_objectMaterials.push_back(woodMaterial);

	//I added the brick texture for the wall
	OBJECT_MATERIAL brickMaterial;
	//The diffuse for brick material
	brickMaterial.diffuseColor = glm::vec3(0.65f, 0.25f, 0.16f);
	brickMaterial.specularColor = glm::vec3(0.12f, 0.10f, 0.08f);
	brickMaterial.shininess = 8.0f;
	brickMaterial.tag = "brick";

	//This adds brick to the materials
	m_objectMaterials.push_back(brickMaterial);

	//I added the felt texture for the tennis ball
	OBJECT_MATERIAL feltMaterial;
	//The diffuse for felt material
	feltMaterial.diffuseColor = glm::vec3(0.20f, 0.20f, 0.20f);
	//The specular for felt material
	feltMaterial.specularColor = glm::vec3(0.75f, 0.75f, 0.75f);
	//The shininess for felt material
	feltMaterial.shininess = 5.0f;
	feltMaterial.tag = "felt";

	//This adds felt to the materials
	m_objectMaterials.push_back(feltMaterial);

	//I added the cardboard texture for the grits and snack cake boxes
	OBJECT_MATERIAL cardboardMaterial;
	//The diffuse for cardboard material
	cardboardMaterial.diffuseColor = glm::vec3(0.65f, 0.45f, 0.25f);
	//The specular for cardboard material
	cardboardMaterial.specularColor = glm::vec3(0.25f, 0.25f, 0.25f);
	//The shininess for cardboard material
	cardboardMaterial.shininess = 16.0f;
	cardboardMaterial.tag = "cardboard";

	//This adds cardboard to the materials
	m_objectMaterials.push_back(cardboardMaterial);

	//I added the metal texture for the soup cans
	OBJECT_MATERIAL metalMaterial;
	//The diffuse for metal material
	metalMaterial.diffuseColor = glm::vec3(0.50f, 0.50f, 0.55f);
	//The specular for metal material
	metalMaterial.specularColor = glm::vec3(0.95f, 0.95f, 1.0f);
	//The shininess for metal material
	metalMaterial.shininess = 64.0f;
	metalMaterial.tag = "metal";

	//This adds metal to the materials
	m_objectMaterials.push_back(metalMaterial);

	//I added a slightly glossy paper texture for the soup can labels
	OBJECT_MATERIAL paperMaterial;
	//The diffuse for  paper material
	paperMaterial.diffuseColor = glm::vec3(0.25f, 0.25f, 0.25f);
	//The specular for paper material
	paperMaterial.specularColor = glm::vec3(0.85f, 0.85f, 0.85f);
	//The shininess for paper material
	paperMaterial.shininess = 20.0f;
	paperMaterial.tag = "paper";

	//This adds paper to the materials
	m_objectMaterials.push_back(paperMaterial);
}


//This is to set up the lights for the scene
void SceneManager::SetupSceneLights()
{
	m_pShaderManager->setBoolValue(g_UseLightingName, true); //This lets the light be calculated and shown
	//This is the light that is directly on the scene, which is from in front of the scene
	m_pShaderManager->setVec3Value("directionalLight.direction", 0.0f, -0.5f, -1.0f);
	//This is the ambient lighting 
	m_pShaderManager->setVec3Value("directionalLight.ambient", 0.22f, 0.22f, 0.22f);
	//This is the diffuse lighting
	m_pShaderManager->setVec3Value("directionalLight.diffuse", 0.85f, 0.85f, 0.85f);
	//This is the specular lighting
	m_pShaderManager->setVec3Value("directionalLight.specular", 0.5f, 0.5f, 0.5f);
	//This makes the light visible
	m_pShaderManager->setBoolValue("directionalLight.bActive", true);

	//This is the light that comes from behind the scene, which is from in front of the scene
	m_pShaderManager->setVec3Value("pointLight[0].position", -8.0f, 13.0f, 12.0f);
	//This is the ambient lighting 
	m_pShaderManager->setVec3Value("pointLight[0].ambient", 0.05f, 0.05f, 0.05f);
	//This is the diffuse lighting
	m_pShaderManager->setVec3Value("pointLight[0].diffuse", 0.65f, 0.65f, 0.65f);
	//This is the specular lighting
	m_pShaderManager->setVec3Value("pointLight[0].specular", 0.3f, 0.3f, 0.3f);
	//This makes the light visible
	m_pShaderManager->setBoolValue("pointLight[0].bActive", true);

	//This is the light that comes from the back left of the scene, which is from in front of the scene
	m_pShaderManager->setVec3Value("pointLight[1].position", -12.0f, 11.0f, -8.0f);
	//This is the ambient lighting 
	m_pShaderManager->setVec3Value("pointLight[1].ambient", 0.04f, 0.04, 0.04f);
	//This is the diffuse lighting
	m_pShaderManager->setVec3Value("pointLight[1].diffuse", 0.55f, 0.55f, 0.55f);
	//This is the specular lighting
	m_pShaderManager->setVec3Value("pointLight[1].specular", 0.25f, 0.25f, 0.25f);
	//This makes the light visible
	m_pShaderManager->setBoolValue("pointLight[1].bActive", true);

	//This is the light that comes from the back right of the scene, which is from in front of the scene
	m_pShaderManager->setVec3Value("pointLight[2].position", 12.0f, 11.0f, -8.0f);
	//This is the ambient lighting 
	m_pShaderManager->setVec3Value("pointLight[2].ambient", 0.05f, 0.05f, 0.05f);
	//This is the diffuse lighting
	m_pShaderManager->setVec3Value("pointLight[2].diffuse", 0.55f, 0.55f, 0.55f);
	//This is the specular lighting
	m_pShaderManager->setVec3Value("pointLight[2].specular", 0.25f, 0.25f, 0.25f);
	//This makes the light visible
	m_pShaderManager->setBoolValue("pointLight[2].bActive", true);

	//I wanted a deeper yellow spotlight to represent the ceiling light
	//This should position the light coming from above the objects
	m_pShaderManager->setVec3Value("spotLight.position", 0.0f, 18.0f, 0.0f);
	m_pShaderManager->setVec3Value("spotLight.direction", 0.0f, -1.0f, 0.0f);
	//This is the ambient lighting 
	m_pShaderManager->setVec3Value("spotLight.ambient", 0.09f, 0.07f, 0.04f);
	//This is the diffuse lighting
	m_pShaderManager->setVec3Value("spotLight.diffuse", 1.0f, 0.9f, 0.72f);
	//This is the specular lighting
	m_pShaderManager->setVec3Value("spotLight.specular", 0.65f, 0.58f, 0.45f);
	//This makes the light constant when the scene is moved around in
	m_pShaderManager->setFloatValue("spotLight.constant", 1.0f);
	//This will make the light dimmer quicker if the camera moves away from the scene
	m_pShaderManager->setFloatValue("spotLight.linear", 0.09f);
	//This will make the light dimmer the further the camera is from the scene
	m_pShaderManager->setFloatValue("spotLight.quadratic", 0.032f);
	//This will make the top of the objects be brighter if the light is on top of it
	m_pShaderManager->setFloatValue("spotLight.cutOff", glm::cos(glm::radians(30.0f)));
	//This will make areas outside the direct light dimmer
	m_pShaderManager->setFloatValue("spotLight.outerCutOff", glm::cos(glm::radians(45.0)));
	//This makes the spotlight visible
	m_pShaderManager->setBoolValue("spotLight.bActive", true);
}

/***********************************************************
 *  PrepareScene()
 *
 *  This method is used for preparing the 3D scene by loading
 *  the shapes, textures in memory to support the 3D scene 
 *  rendering
 ***********************************************************/
void SceneManager::PrepareScene()
{
	// only one instance of a particular mesh needs to be
	// loaded in memory no matter how many times it is drawn
	// in the rendered 3D scene
	//The textures need to also loaded in
	LoadSceneTextures();
	//This will define the materials in the scene
	DefineObjectMaterials();
	//This will show the lighting in the scene
	SetupSceneLights();

	m_basicMeshes->LoadPlaneMesh();
	m_basicMeshes->LoadConeMesh(); //I need this for 2 cones
	m_basicMeshes->LoadSphereMesh(); //I need this for the half sphere and regular sphere
	m_basicMeshes->LoadBoxMesh(); //I need this for the boxes
	m_basicMeshes->LoadCylinderMesh(); //I need this for the 2 soup cans
	m_basicMeshes->LoadTorusMesh(); //I need this for the tops of the soup cans
}

/***********************************************************
 *  RenderScene()
 *
 *  This method is used for rendering the 3D scene by 
 *  transforming and drawing the basic 3D shapes
 ***********************************************************/
void SceneManager::RenderScene()
{
	RenderTableandBackground();
	RenderCattoy();
	RenderTennisBall();
	RenderGritsBox();
	RenderSnackCakeBox();
	RenderCan1();
	RenderCan2();
}
/*
TABLE AND BACKGROUND
*/
void SceneManager::RenderTableandBackground()
{
	// declare the variables for the transformations
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;

	/*** Set needed transformations before drawing the basic mesh.  ***/
	/*** This same ordering of code should be used for transforming ***/
	/*** and drawing all the basic 3D shapes.						***/
	/******************************************************************/
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(15.0f, 1.0f, 15.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.0f, 0.0f, 0.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	//SetShaderColor(1, 1, 1, 1);
	//I added a table texture for the top of the table
	SetShaderTexture("tabletop");
	//Then I adjusted the UV texture scale to make the texture stick to the shape
	SetTextureUVScale(1.0, 1.0);
	SetShaderMaterial("wood");

	// draw the mesh with transformation values
	m_basicMeshes->DrawPlaneMesh();

	//Background for the scene
	scaleXYZ = glm::vec3(15.0f, 1.0f, 15.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 90.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	//This is the position
	positionXYZ = glm::vec3(0.0f, 14.8f, -15.5f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	//This is the texture for the wall
	SetShaderTexture("wall");
	SetTextureUVScale(1.0, 1.0);
	SetShaderMaterial("brick");

	//The plane mesh for the wall
	m_basicMeshes->DrawPlaneMesh();
	/****************************************************************/
}

	/*
	CAT TOY
	*/
void SceneManager::RenderCattoy() {
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;
	//Cone 1
	scaleXYZ = glm::vec3(2.95f, 9.3f, 2.95f);

	//I did not change the rotation of the first tapered cylinder
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	//I moved the first tapered cylinder to the left, so I changed the X value and brough it forward by changing the Z value
	positionXYZ = glm::vec3(-7.0f, 0.1f, 5.0f);

	//Cone transformations
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	//I changed the color to be seashell white
	//SetShaderColor(1.0f, 0.961f, 0.863f, 1.0f);

	//I added the texture for the base of the cat toy
	SetShaderTexture("cattoybase");
	//This is the overlay for the lights and their labels
	SetShaderTextureOverlay("cattoylights");
	//Then I adjusted the UV texture scale to make the texture stick to the shape
	SetTextureUVScale(1.0, 1.0);
	//This edits the UV for the overlay so it doesn't wrap around the cat toy
	SetOverlayUVScale(0.10f, 0.10f);
	SetOverlayUVOffset(0.135f, 0.165f);

	SetShaderMaterial("plastic");
	//This will show the first cone
	m_basicMeshes->DrawConeMesh();
	SetShaderTextureOverlay("");


	//Cone 2, I made it shorter than the first cone
	scaleXYZ = glm::vec3(2.0f, 1.5f, 2.0f);

	//I rotated the second cone so that it was upside down on the X
	XrotationDegrees = 180.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	//I moved the first cone to the left, so I changed the X value and brough it forward by changing the Z value so it sat directly ontop of the first tapered cylinder
	positionXYZ = glm::vec3(-7.0f, 10.3f, 5.0f);

	//Cone transformations
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	//I changed the color to be dark orange
	//SetShaderColor(1.0f, 0.549f, 0.0f, 1.0f);
	//I added the texture for the top of the cat toy
	SetShaderTexture("cattoytop");
	//Then I adjusted toe UV texture scale to make the texture stick to the shape
	SetTextureUVScale(1.0, 1.0);
	//I added the shader material to the object for lighting
	SetShaderMaterial("plastic");

	//This will show the second cone
	m_basicMeshes->DrawConeMesh();

	//Half Sphere
	scaleXYZ = glm::vec3(2.0f, 0.8f, 2.0f);

	//I did not rotate the half sphere
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	//I moved the half sphere to the same X position, but put it above the second cone
	positionXYZ = glm::vec3(-7.0f, 10.25f, 5.0f);

	//Half sphere transformation
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	//I changed the color to be dark orange
	//SetShaderColor(1.0f, 0.549f, 0.0f, 1.0f);
	//I added the texture for the top of the cat toy
	SetShaderTexture("cattoytop");
	SetShaderMaterial("plastic");
	//Then I adjusted toe UV texture scale to make the texture stick to the shape
	SetTextureUVScale(1.0, 1.0);

	//This will show the half sphere
	m_basicMeshes->DrawHalfSphereMesh();
}
	
	/****************************************************************/


	/*
	TENNIS BALL
	*/
void SceneManager::RenderTennisBall()
{
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;
	//Sphere
	scaleXYZ = glm::vec3(1.5f, 1.5f, 1.5f);

	//I did not rotate the sphere
	XrotationDegrees = -90.0f;
	YrotationDegrees = 180.0f;
	ZrotationDegrees = 0.0f;

	//I made the first light towards the middle-left of the cat toy
	positionXYZ = glm::vec3(-3.1f, 1.5f, 7.35f);

	//Sphere Transformations
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	//This will make the spheres yellow
	//SetShaderColor(1.0f, 1.0f, 0.0f, 1.0f);
	//I added the texture for the top of the cat toy
	SetShaderTexture("ball");
	//Then I adjusted the UV texture scale to make the texture stick to the shape
	SetTextureUVScale(1.0, 1.0);
	SetShaderMaterial("felt");

	//This will show the sphere
	m_basicMeshes->DrawSphereMesh();
}
	/****************************************************************/


	/*
	GRITS BOX
	*/
void SceneManager::RenderGritsBox()
{
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;
	//I wanted to make the box almost the same height as the cat toy
	scaleXYZ = glm::vec3(5.4f, 7.3f, 2.95f);

	//I did not rotate the box 
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	//I put this box behind the cat toy and the tennis ball
	positionXYZ = glm::vec3(-1.1f, 3.75f, 3.5f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ
	);

	//I made the box white before texturing to ensure it is in the position I want it in
	//SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
	//This gives the grits box the cardboard material
	SetShaderMaterial("cardboard");
	//This will set the UV scale
	SetTextureUVScale(1.0f, 1.0f);

	//This will add the front image from the instant grits box
	SetShaderTexture("front1");
	//This will add the texture only to the front of the box
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_front);

	//This will add the back image from the instant grits box
	SetShaderTexture("back1");
	//This will add the texture only to the back of the box
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_back);

	//This will add the top image from the instant grits box (this is also used for the bottom)
	SetShaderTexture("top");
	//This will add the texture only to the top of the box
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_top);

	//This will add the bottom image from the instant grits box
	SetShaderTexture("bottom");
	//This will add the texture only to the bottom of the box
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_bottom);

	//This will add the side image from the left side of the instant grits box
	SetShaderTexture("box1end1");
	//This will add the texture only to the left side of the box
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_left);

	//This will add the side image from the right side of the instant grits box
	SetShaderTexture("box1end2");
	//This will add the texture only to the right side of the box
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_right);
}
	/****************************************************************/


	/*
	CHRISTMAS TREE CAKES BOX
	*/
void SceneManager::RenderSnackCakeBox()
{
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;
	//This box is longer and skinner than the grits box
	scaleXYZ = glm::vec3(10.0f, 4.0f, 1.5f);

	//I rotated the box slightly on Y to make it slightly askew 
	XrotationDegrees = -2.0f;
	YrotationDegrees = 13.0f;
	ZrotationDegrees = 0.0f;

	//I put this box on top of the grits box
	positionXYZ = glm::vec3(2.0f, 9.45f, 3.5f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ
	);

	//I made the box white before texturing to ensure it is in the position I want it in
	//SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
	//This gives the cardboard material to the box
	SetShaderMaterial("cardboard");
	//This is for the UV scale for the textures
	SetTextureUVScale(1.0f, 1.0f);
	//This sets the front of the box with the front of the Christmas Tree cakes box
	SetShaderTexture("front2");
	//This will have the correct image show only on the area I need it to show
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_front);

	//this sets the back of the box with the back of the Christmas Tree cakes box
	SetShaderTexture("back2");
	//With will have the correct image show only on the area I need it to
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_back);

	//This sets the sides of the box to the same image like the Christmas Tree cakes box
	SetShaderTexture("front2");
	//This will have the correct image show on both sides (top and bottom) 
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_top);

	//This sets the sides of the box to the same image like the Christmas Tree cakes box
	SetShaderTexture("front2");
	//This will have the correct image show on both sides (top and bottom) 
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_bottom);

	//This sets the left side of the box to have the same image like the Christmas Tree cakes box
	SetShaderTexture("box2end1");
	//This will have the correct image only show on the left end of the box
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_left);

	//This sets the right side of the box to have the same image like the Christmas Tree cakes box
	SetShaderTexture("box2end2");
	//This will have the correct image only show on the right end of the box
	m_basicMeshes->DrawBoxMeshSide(ShapeMeshes::box_right);
}
	/****************************************************************/

	/*
	HOMESTYLE SOUP CAN
	*/
void SceneManager::RenderCan1()
{
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;
	//This can is wider than the can on top of it
	scaleXYZ = glm::vec3(1.5f, 3.75f, 1.5f);

	//I did not rotate the cylinder 
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	//I put this cylinder to the right of the grits and snack cake box
	positionXYZ = glm::vec3(3.3f, 0.1f, 4.8f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ
	);
	//I made the cylinder white before texturing to ensure it is in the position I want it in
	//SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
	//This gives the can label the paper material
	SetShaderMaterial("paper");
	//This will set the UV scale
	SetTextureUVScale(1.0f, 1.0f);


	//This will add the soup label to the can
	SetShaderTexture("souplabel1");
	//This will only have the texture wrap around the cylinder without covering the top or bottom
	m_basicMeshes->DrawCylinderMesh(false, false, true);
	//This will add the pull tab to the top of the can
	SetShaderTexture("canlid");
	//This will only add the texture to the top of the can
	m_basicMeshes->DrawCylinderMesh(true, false, false);
	//This will add the can bottom texture to the bottom of the can
	SetShaderTexture("canbottom");
	//this will only add the texture to the bottom of the can
	m_basicMeshes->DrawCylinderMesh(false, true, false);


	//Torus
	//This is for the rim of the bottom soup can
	scaleXYZ = glm::vec3(1.28f, 0.12f, 1.28f);

	//I did not rotate the torus
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	//I added this torus to the top of the bottom soup can 
	positionXYZ = glm::vec3(3.3f, 3.85f, 4.8f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ
	);

	//SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
	//I added the metal texture to the torus
	SetShaderTexture("canmetal");
	//I added the can metal texture to the rim of the soup can
	SetShaderMaterial("metal");
	//This is for the UV scale for the textures
	SetTextureUVScale(1.0f, 1.0f);


	//This makes the torus visible
	m_basicMeshes->DrawTorusMesh();
}
	/****************************************************************/


	/*
	BEAN AND BACON SOUP CAN
	*/
void SceneManager::RenderCan2()
{
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;
	//This can is less wider than the can under it
	scaleXYZ = glm::vec3(1.25f, 3.5f, 1.25f);

	//I did not rotate the cylinder 
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	//I put this cylinder to the right of the grits and snack cake box
	positionXYZ = glm::vec3(3.3f, 3.75f, 4.8f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ
	);
	// I made the cylinder white before texturing to ensure it is in the position I want it in
	//SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
	//This gives the can label the paper material
	SetShaderMaterial("paper");
	//This will set the UV scale
	SetTextureUVScale(1.0f, 1.0f);


	//This will add the soup label to the can
	SetShaderTexture("souplabel2");
	//This will only have the texture wrap around the cylinder without covering the top or bottom
	m_basicMeshes->DrawCylinderMesh(false, false, true);
	//This will add the pull tab to the top of the can
	SetShaderTexture("canlid");
	//This will only add the texture to the top of the can
	m_basicMeshes->DrawCylinderMesh(true, false, false);
	//This will add the can bottom texture to the bottom of the can
	SetShaderTexture("canbottom");
	//this will only add the texture to the bottom of the can
	m_basicMeshes->DrawCylinderMesh(false, true, false);

	//Torus
	//This is for the rim of the bottom soup can
	scaleXYZ = glm::vec3(1.08f, 0.12f, 1.08f);

	//I did not rotate the torus
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	//I added this torus to the top of the bottom soup can 
	positionXYZ = glm::vec3(3.3f, 7.25f, 4.8f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ
	);

	//SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
	//I added the metal texture to the torus
	SetShaderTexture("canmetal");
	//I added the can metal texture to the rim of the soup can
	SetShaderMaterial("metal");
	//This is for the UV scale for the textures
	SetTextureUVScale(1.0f, 1.0f);

	//This makes the torus visible
	m_basicMeshes->DrawTorusMesh();
}
