#include<windows.h>
#include<stdio.h>
#include<stdlib.h>
#include<vector>

//Vulkan related header files
#define VK_USE_PLATFORM_WIN32_KHR //It states what to include, changes as per platform.
#include<vulkan/vulkan.h>

//GLM related macros and header files.
#define GLM_FORCE_RADIANCE//Force GLM to take angles in radians.
#define GLM_FORCE_DEPTH_ZERO_TO_ONE //Consider Depth as 0 to 1
#include"glm/glm.hpp" //cpp specific header file.
#include"glm/gtc/matrix_transform.hpp" //gtc is glm for texture compression.

//header file for texture
#define STB_IMAGE_IMPLEMENTATION
#include"stb_image.h"

//to save png to know what is texture loaded or read in GLB
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include"stb_image_write.h"

#define CGLTF_IMPLEMENTATION
#include"cgltf.h"

//vulkan related libraries
#pragma comment(lib,"vulkan-1.lib")
#pragma comment(lib,"user32.lib")
#pragma comment(lib,"kernel32.lib")
#pragma comment(lib,"gdi32.lib")


#define WIN_WIDTH 800
#define WIN_HEIGHT 600

LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

const char * gpSzAppName="ARTR";//manual change 1


DWORD dwStyle;
WINDOWPLACEMENT wpPrev = { sizeof(WINDOWPLACEMENT) };
BOOL gbFullscreen = FALSE;

BOOL bWindowMinimized = FALSE;

HWND gHwnd = NULL;
FILE* gpFile = NULL;
BOOL gbActiveWindow = FALSE;
//HDC gHdc = NULL;
//HGLRC gHglrc = NULL;



//Vulkan related global variables
//Instance extension related variables
uint32_t enabledInstanceExtensionCount = 0;
const char * enabledInstanceExtensionNames_array[3];//VK_KHR_SURFACE_EXTENSION_NAME and VK_KHR_WIN32_SURFACE_EXTENSION_NAME (VK_EXT_DEBUG_REPORT_EXTENSION_NAME added in Validation so 3)

//Vulkan Instance
VkInstance vkInstance = VK_NULL_HANDLE;

//Vulkan presentation surface
VkSurfaceKHR vkSurfaceKHR = VK_NULL_HANDLE;

//Vulkan Physical device related global variables
VkPhysicalDevice vkPhysicalDevice_selected = VK_NULL_HANDLE;
uint32_t graphicsQueueFamilyNotation_selected = UINT32_MAX;
VkPhysicalDeviceMemoryProperties vkPhysicalDeviceMemoryProperties;


uint32_t physicalDeviceCount = 0;
VkPhysicalDevice* vkPhysicalDevice_array = NULL;

//Device extension related variables
uint32_t enabledDeviceExtensionCount = 0;
const char * enabledDeviceExtensionNames_array[1];//VK_KHR_SWAPCHAIN_EXTENSION_NAME


//Vulkan device
VkDevice vkDevice = VK_NULL_HANDLE;

//GetDeviceQueue
VkQueue vkQueue=VK_NULL_HANDLE;

//Color Format and Color Space
VkFormat vkFormat_color = VK_FORMAT_UNDEFINED;
VkColorSpaceKHR vkColorSpaceKHR = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;

//Presentation Mode
VkPresentModeKHR vkPresentModeKHR = VK_PRESENT_MODE_FIFO_KHR;

//Swapchain
int winWidth = WIN_WIDTH;
int winHeight = WIN_HEIGHT;
VkSwapchainKHR vkSwapchainKHR = VK_NULL_HANDLE;
VkExtent2D vkExtent2D_swapchain;

//Swapchain Images and Swapchain ImageViews 
uint32_t swapChainImageCount = UINT32_MAX;
VkImage* swapChainImage_array = NULL;
VkImageView* swapChainImageViews_array = NULL; 

//CommandPool
VkCommandPool vkCommandPool = VK_NULL_HANDLE;

//CommandBuffer
VkCommandBuffer* vkCommandBuffer_array = NULL;

//Renderpass
VkRenderPass vkRenderPass=VK_NULL_HANDLE;

//VkFrameBuffer
VkFramebuffer* vkFrameBuffer_array = NULL;

//Fence and Semaphore
VkSemaphore vkSemaphore_backbuffer = VK_NULL_HANDLE;
VkSemaphore vkSemaphore_rendercomplete = VK_NULL_HANDLE;

VkFence* vkFence_array = NULL;

//ClearColor Values
VkClearColorValue vkClearColorValue;
/*
//VK_FORMAT_B8G8R8A8_UNORM;//all UNORM are floats so float32[4]
typedef union VkClearColorValue {
    float       float32[4];
    int32_t     int32[4];
    uint32_t    uint32[4];
} 
*/

BOOL bInitialized = FALSE;

uint32_t currentImageIndex = UINT32_MAX;

//Validation
BOOL bValidation = TRUE;
uint32_t enabledValidationLayerCount = 0;
const char* enabledValidationLayerNames_array[1]; //for VK_LAYER_KHRONOS_validation
VkDebugReportCallbackEXT vkDebugReportCallbackEXT = VK_NULL_HANDLE;
PFN_vkDestroyDebugReportCallbackEXT vkDestroyDebugReportCallbackEXT_fnptr = NULL;
//enabledInstanceExtensionNames_array is made 3 array.


//Vertex Buffer related variables.
typedef struct {
	VkBuffer vkBuffer;
	VkDeviceMemory vkDeviceMemory;
}VertexData;

//position
VertexData vertexData_position;
VertexData vertexData_normal;
VertexData vertexData_texcoord;


//Uniform related declarations
struct MyUniformData
{
	//Matrices related uniform
	glm::mat4 modelMatrix;
	glm::mat4 viewMatrix;
	glm::mat4 projectionMatrix;

	//light related uniform
	float lightDiffuse[4];
	float lightPosition[4];
	float materialDiffuse[4];
	
	//key press related uniform
	unsigned int LKeyIsPressed;
};

struct UniformData
{
	VkBuffer vkBuffer;
	VkDeviceMemory vkDeviceMemory;
};

UniformData uniformData;

VkShaderModule vkShaderModule_vertex_shader = VK_NULL_HANDLE;
VkShaderModule vkShaderModule_fragment_shader = VK_NULL_HANDLE;

//descriptorSe layut
VkDescriptorSetLayout vkDescriptorSetLayout = VK_NULL_HANDLE;

VkPipelineLayout vkPipelineLayout = VK_NULL_HANDLE;

//Descriptor pool
VkDescriptorPool vkDescriptorPool = VK_NULL_HANDLE;

//Descriptor Set
VkDescriptorSet vkDescriptorSet = VK_NULL_HANDLE;

//Pipeline
VkViewport vkViewport;
VkRect2D vkRect2D_scissor;
VkPipeline vkPipeline = VK_NULL_HANDLE;

//For Rotation
float angle = 0.0f;



//For Depth changes
VkFormat vkFormat_depth = VK_FORMAT_UNDEFINED;
VkImage vkImage_depth = VK_NULL_HANDLE;
VkDeviceMemory vkDeviceMemory_depth = VK_NULL_HANDLE;
VkImageView vkImageView_depth = VK_NULL_HANDLE;


VkClearDepthStencilValue vkClearDepthStencilValue;

BOOL bLight = FALSE;

std::vector<glm::vec3> vertices_mandir;
std::vector<glm::vec2> uvs_mandir;
std::vector<glm::vec3> normals_mandir;
std::vector<glm::vec4> colors_mandir;

//Texture related global data
VkImage vkImage_texture = VK_NULL_HANDLE;
VkDeviceMemory vkDeviceMemory_texture = VK_NULL_HANDLE;
VkImageView vkImageView_texture = VK_NULL_HANDLE;
VkSampler vkSampler_texture = VK_NULL_HANDLE;

//For GLB model texture need GLB data 
const uint8_t* glbModelTextureBytes = NULL;
int glbModelTextureSize = 0;
cgltf_data* gltfData = NULL;

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdLine, int iCmdShow)
{
	
	WNDCLASSEX wndclassex;
	HWND hwnd;
	MSG msg;
	TCHAR szAppName[255];
	int iResult = 0;
	BOOL bDone = FALSE;
	VkResult vkResult = VK_SUCCESS;

	VkResult Initialize(void); // changed return type.
	VkResult Display(void);
	void Update(void);
	void UnInitialize(void);

	gpFile = fopen("SSK_LOGFILE.txt", "w");

	if (NULL == gpFile )
	{
		MessageBox(NULL, TEXT("Cannot open file..."), TEXT("ERROR!!"), MB_OK);
		exit(EXIT_FAILURE);
	}
	else
	{
		wsprintf(szAppName,TEXT("%s"),gpSzAppName);//manaul change 2
		fprintf(gpFile, "WinMain():-Log file created and opened successfully!!!\n");
	}

	int x = GetSystemMetrics(SM_CXSCREEN);
	int y = GetSystemMetrics(SM_CYSCREEN);

	int xmid = x / 2;
	int ymid = y / 2;

	x = xmid - (800 / 2);
	y = ymid - (600 / 2);

	wndclassex.cbSize = sizeof(WNDCLASSEX);
	wndclassex.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
	wndclassex.cbClsExtra = 0;
	wndclassex.cbWndExtra = 0;
	wndclassex.lpszClassName = szAppName;
	wndclassex.lpszMenuName = NULL;
	wndclassex.hIcon = LoadIcon(NULL, IDI_APPLICATION);
	wndclassex.hIconSm = LoadIcon(NULL, IDI_APPLICATION);
	wndclassex.hCursor = LoadCursor(NULL, IDC_ARROW);
	wndclassex.hInstance = hInstance;
	wndclassex.lpfnWndProc = WndProc;
	wndclassex.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);

	RegisterClassEx(&wndclassex);


	hwnd = CreateWindowEx(WS_EX_ACCEPTFILES, szAppName, TEXT("01-SSK:Vulkan"),
		WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_CLIPSIBLINGS | WS_VISIBLE,
		x, y,
		WIN_WIDTH, WIN_HEIGHT, NULL, NULL, hInstance, NULL);

	gHwnd = hwnd;

	if (!hwnd)
	{
		MessageBox(NULL, TEXT("CreateWindowEx() failed!!!"), TEXT("!!ERROR!!"), MB_OK | MB_ICONSTOP | MB_TOPMOST);
		exit(EXIT_FAILURE);
	}

	vkResult = Initialize();

	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "WinMain():-Initialize() is failed\n");
		//MessageBox(hwnd, TEXT("Initialize() failed!!!"), TEXT("Error"), MB_OK | MB_ICONERROR);
		DestroyWindow(hwnd);
		hwnd = NULL;
	}else
	{
		fprintf(gpFile, "WinMain():-Initialize() succeeded\n");
	}


	ShowWindow(hwnd, iCmdShow);
	SetForegroundWindow(hwnd);
	SetFocus(hwnd);


	while (FALSE == bDone)
	{
		if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
		{
			if (WM_QUIT == msg.message)
			{
				bDone = TRUE;
			}
			else
			{
				TranslateMessage(&msg);
				DispatchMessage(&msg);
			}
		}
		else
		{
			if (TRUE == gbActiveWindow)
			{
				if(FALSE == bWindowMinimized)
				{
					vkResult=Display(); //Step 1: for RESIZE.
					if(VK_FALSE != vkResult && VK_SUCCESS != vkResult && VK_ERROR_OUT_OF_DATE_KHR != vkResult && VK_SUBOPTIMAL_KHR != vkResult) //Step 1: for RESIZE.
					{
							fprintf(gpFile, "WinMain():- Call to Display() failed!!\n"); //Step 1: for RESIZE.
							bDone = TRUE; //Step 1: for RESIZE.
					}

					if (TRUE == gbActiveWindow)
					{
						Update();
					}
				}
			}
		}

	}

	UnInitialize();

	return ((int)msg.wParam);
}


LRESULT CALLBACK WndProc(HWND hwnd, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
	VkResult Resize(int, int);
	void UnInitialize(void);
	void ToggleFullscreen(void);

	TCHAR str[] = TEXT("HELLO WORLD!!");

	switch (iMsg)
	{
	case WM_CREATE:
		fprintf(gpFile, "WndProc():-Program started successfully!\n");
		memset((void *)&wpPrev,0,sizeof(WINDOWPLACEMENT));
		wpPrev.length = sizeof(WINDOWPLACEMENT);
		//memset karaicha WINDOWPLACEMENT wpprev sathi.
		//wpPrev.length=sizeof(WINDOWPLACEMENT);
		break;
	case WM_SETFOCUS:
		gbActiveWindow = TRUE;
		break;
	case WM_KILLFOCUS:
		gbActiveWindow = FALSE;
		break;
	case WM_SIZE:
		if(SIZE_MINIMIZED == wParam)
		{
			bWindowMinimized = TRUE;
		}
		else
		{
			//many cases..handle further.
			bWindowMinimized = FALSE;
			Resize(LOWORD(lParam), HIWORD(lParam));
		}
		break;
	case WM_KEYDOWN:
		switch (wParam)
		{
		case VK_ESCAPE:
			DestroyWindow(hwnd);
			break;
		case 0x46:
			if (FALSE == gbFullscreen)
			{
				ToggleFullscreen();
				gbFullscreen = TRUE;
			}
			else
			{
				ToggleFullscreen();
				gbFullscreen = FALSE;
			}
			break;
		case 0x4c:
			if(FALSE == bLight)
			{
				bLight = TRUE;
			}
			else
			{
				bLight = FALSE;
			}
		default:
			break;
		}
		break;
	case WM_DESTROY:
		UnInitialize();
		PostQuitMessage(0);
		break;
	case WM_CLOSE:
		UnInitialize();
		DestroyWindow(hwnd);
		break;
	default:
		break;
	}
	return (DefWindowProc(hwnd, iMsg, wParam, lParam));
}

void ToggleFullscreen(void)
{
	MONITORINFO mi = { sizeof(MONITORINFO) };
	BOOL bGetWindowPlacement = FALSE;
	BOOL bGetMonitorInfo = FALSE;
	if (FALSE == gbFullscreen)
	{
		dwStyle = GetWindowLong(gHwnd, GWL_STYLE);
		if (dwStyle & WS_OVERLAPPEDWINDOW) 
		{
			bGetWindowPlacement = GetWindowPlacement(gHwnd, &wpPrev);
			bGetMonitorInfo = GetMonitorInfo(MonitorFromWindow(gHwnd, MONITORINFOF_PRIMARY), &mi);
			if (bGetWindowPlacement && bGetMonitorInfo)
			{
				SetWindowLong(gHwnd, GWL_STYLE, dwStyle & ~WS_OVERLAPPEDWINDOW);
				SetWindowPos(gHwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top,
						mi.rcMonitor.right - mi.rcMonitor.left,
						mi.rcMonitor.bottom - mi.rcMonitor.top,
						SWP_NOZORDER | SWP_FRAMECHANGED);
			}
		}
		ShowCursor(FALSE);
	}
	else
	{
		SetWindowLong(gHwnd, GWL_STYLE, dwStyle | WS_OVERLAPPEDWINDOW);
		SetWindowPlacement(gHwnd, &wpPrev);
		SetWindowPos(gHwnd, HWND_TOP, 0, 0, 0, 0, 
				SWP_NOMOVE | SWP_NOSIZE | SWP_NOOWNERZORDER | SWP_NOZORDER | SWP_FRAMECHANGED);
		ShowCursor(TRUE);
	}
}


VkResult Initialize(void)
{
	//Function declarations
	VkResult createVulkanInstance(void);
	VkResult getSupportedSurface(void);
	VkResult getPhysicalDevice(void);
	VkResult printVkInfo(void);
	VkResult createVulkanDevice(void);
	void getDeviceQueue(void);
	VkResult createSwapchain(VkBool32); //parameter will be used too later but we are making arangements before only.(vsync(check))

	VkResult createImagesAndImageViews(void);

	VkResult createCommandPool(void);

	VkResult createCommandBuffers(void);
//--
	VkResult createVertexBuffer(void);

	// VkResult createTexture(const char *);
	VkResult createTexture(void);

	VkResult createUniformBuffer(void);
//--
	VkResult createShaders(void);

	VkResult createDescriptorSetLayout(void);

	VkResult createPipelineLayout(void);

	VkResult createDescriptorPool(void);

	VkResult createDescriptorSet(void);

	VkResult createRenderPass(void);
//---
	VkResult createPipeline(void);
//--
	VkResult createFrameBuffers(void);

	VkResult createSemaphores(void);

	VkResult createFences(void);

	VkResult buildCommandBuffers(void);



	// Variable declarations
	VkResult vkResult = VK_SUCCESS;

	//Code
	vkResult = createVulkanInstance();
	if (VK_SUCCESS != vkResult)
	{
	 	fprintf(gpFile, "Initialize():-createVulkanInstance() is failed (%d)\n",vkResult);
	 	return vkResult;
	}
	else
	{
	 	fprintf(gpFile, "Initialize():-createVulkanInstance() succeeded\n");
	}

	//Create Vulkan Presentation surface
	vkResult = getSupportedSurface();
	if (VK_SUCCESS != vkResult)
	{
	 	fprintf(gpFile, "Initialize():-getSupportedSurface() is failed (%d)\n",vkResult);
	 	return vkResult;
	}
	else
	{
	 	fprintf(gpFile, "Initialize():-getSupportedSurface() succeeded\n");
	}

	//Enumerate and select required physical device and its queue family index
	vkResult = getPhysicalDevice();
	if (VK_SUCCESS != vkResult)
	{
	 	fprintf(gpFile, "Initialize():-getPhysicalDevice() is failed (%d)\n",vkResult);
	 	return vkResult;
	}
	else
	{
	 	fprintf(gpFile, "Initialize():-getPhysicalDevice() succeeded\n");
	}

	//Print Vulkan Info
	vkResult = printVkInfo();
	if (VK_SUCCESS != vkResult)
	{
	 	fprintf(gpFile, "Initialize():-printVkInfo() is failed (%d)\n",vkResult);
	 	return vkResult;
	}
	else
	{
	 	fprintf(gpFile, "Initialize():-printVkInfo() succeeded\n");
	}

	vkResult = createVulkanDevice();
	if (VK_SUCCESS != vkResult)
	{
	 	fprintf(gpFile, "Initialize():-createVulkanDevice() is failed (%d)\n",vkResult);
	 	return vkResult;
	}
	else
	{
	 	fprintf(gpFile, "Initialize():-createVulkanDevice() succeeded\n");
	}

	getDeviceQueue();

	vkResult = createSwapchain(VK_FALSE);
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "Initialize():-createSwapchain() is failed (%d)\n",vkResult);
		vkResult = VK_ERROR_INITIALIZATION_FAILED; // return hardcoded failure.
	 	return vkResult;
	}
	else
	{
		fprintf(gpFile, "Initialize():-createSwapchain() succeeded\n");
	}

	//create Vulkan images and image views
	vkResult = createImagesAndImageViews();
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "Initialize():-createImagesAndImageViews() is failed (%d)\n",vkResult);
	 	return vkResult;
	}
	else
	{
		fprintf(gpFile, "Initialize():-createImagesAndImageViews() succeeded\n");
	}

	
	vkResult = createCommandPool();
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "Initialize():-createCommandPool() is failed (%d)\n",vkResult);
	 	return vkResult;
	}
	else
	{
		fprintf(gpFile, "Initialize():-createCommandPool() succeeded\n");
	}

	vkResult = createCommandBuffers();
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "Initialize():-createCommandBuffers() is failed (%d)\n",vkResult);
	 	return vkResult;
	}
	else
	{
		fprintf(gpFile, "Initialize():-createCommandBuffers() succeeded\n");
	}

//--Create Vertex Buffer
	vkResult = createVertexBuffer();
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "Initialize():-createVertexBuffer() is failed (%d)\n",vkResult);
	 	return vkResult;
	}
	else
	{
		fprintf(gpFile, "Initialize():-createVertexBuffer() succeeded\n");
	}

	vkResult = createTexture();
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "Initialize():-createTexture() is failed for texture (%d)\n",vkResult);
		fflush(gpFile);
	 	return vkResult;
	}
	else
	{
		fprintf(gpFile, "Initialize():-createTexture() succeeded for texture \n");
		fflush(gpFile);
	}

	//create Uniform Buffer
	vkResult = createUniformBuffer();
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "Initialize():-createUniformBuffer() is failed (%d)\n",vkResult);
	 	return vkResult;
	}
	else
	{
		fprintf(gpFile, "Initialize():-createUniformBuffer() succeeded\n");
	}

	vkResult = createShaders();
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "Initialize():-createShader() is failed (%d)\n",vkResult);
	 	return vkResult;
	}
	else
	{
		fprintf(gpFile, "Initialize():-createShader() succeeded\n");
	}

	vkResult = createDescriptorSetLayout();
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "Initialize():-createDescriptorSetLayout() is failed (%d)\n",vkResult);
	 	return vkResult;
	}
	else
	{
		fprintf(gpFile, "Initialize():-createDescriptorSetLayout() succeeded\n");
	}

	
	vkResult = createPipelineLayout();
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "Initialize():-createPipelineLayout() is failed (%d)\n",vkResult);
	 	return vkResult;
	}
	else
	{
		fprintf(gpFile, "Initialize():-createPipelineLayout() succeeded\n");
	}


	//Create DescriptorPool
	vkResult = createDescriptorPool();
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "Initialize():-createDescriptorPool() is failed (%d)\n",vkResult);
	 	return vkResult;
	}
	else
	{
		fprintf(gpFile, "Initialize():-createDescriptorPool() succeeded\n");
	}

	//Create DescriptorSet
	vkResult = createDescriptorSet();
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "Initialize():-createDescriptorSet() is failed (%d)\n",vkResult);
	 	return vkResult;
	}
	else
	{
		fprintf(gpFile, "Initialize():-createDescriptorSet() succeeded\n");
	}

//--
	vkResult = createRenderPass();
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "Initialize():-createRenderPass() is failed (%d)\n",vkResult);
	 	return vkResult;
	}
	else
	{
		fprintf(gpFile, "Initialize():-createRenderPass() succeeded\n");
	}

//--
	vkResult = createPipeline();
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "Initialize():-createPipeline() is failed (%d)\n",vkResult);
	 	return vkResult;
	}
	else
	{
		fprintf(gpFile, "Initialize():-createPipeline() succeeded\n");
	}
//--


	vkResult = createFrameBuffers();
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "Initialize():-createFrameBuffer() is failed (%d)\n",vkResult);
	 	return vkResult;
	}
	else
	{
		fprintf(gpFile, "Initialize():-createFrameBuffer() succeeded\n");
	}

	vkResult = createSemaphores();
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "Initialize():-createSemaphores() is failed (%d)\n",vkResult);
	 	return vkResult;
	}
	else
	{
		fprintf(gpFile, "Initialize():-createSemaphores() succeeded\n");
	}


	vkResult = createFences();
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "Initialize():-createFences() is failed (%d)\n",vkResult);
	 	return vkResult;
	}
	else
	{
		fprintf(gpFile, "Initialize():-createFences() succeeded\n");
	}

	//Initialize clear color values
	memset((void *)&vkClearColorValue,0,sizeof(VkClearColorValue));

	//analogous to glClearColor() and more to Direct X 11
	vkClearColorValue.float32 [0] = 0.0f;
	vkClearColorValue.float32 [1] = 0.0f;
	vkClearColorValue.float32 [2] = 0.0f;//blue
	vkClearColorValue.float32 [3] = 1.0f;//opaque

	
	memset((void *)&vkClearDepthStencilValue,0,sizeof(VkClearDepthStencilValue));

	//set default clear depth
	vkClearDepthStencilValue.depth = 1.0f; //is float

	//set default clear stencil value
	vkClearDepthStencilValue.stencil = 0; //clear stencil value is uint32_t

	//build Command Buffers
	vkResult = buildCommandBuffers();
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "Initialize():-buildCommandBuffers() is failed (%d)\n",vkResult);
	 	return vkResult;
	}
	else
	{
		fprintf(gpFile, "Initialize():-buildCommandBuffers() succeeded\n");
	}

	//Initialization is completed.

	bInitialized = TRUE;
	fprintf(gpFile, "Initialize():-Initialization is completed....\n");



	return vkResult;
}

VkResult Display(void)
{
	//variable declarations
	VkResult vkResult = VK_SUCCESS;

	//function declaration
	VkResult Resize(int, int);

	VkResult updateUniformBuffer(void);

	//Code
	//if control comes here before initialization gets completed, return FALSE
	if(FALSE == bInitialized)
	{
		fprintf(gpFile,"Display():- Initialization yet not completed..");
		return ((VkResult)(VK_FALSE));
	}

	if (TRUE == bValidation) 
	{
    	vkQueueWaitIdle(vkQueue);
	}
	//This line is for the below 10 validation errors.
	//If we enable valdation it gives us the error, so to block CPU until GPU finishes entire frame we added above line
	/*
		SSK_VALIDATION: debugReportCallback():- Validation (0) = Validation Error: [ VUID-vkAcquireNextImageKHR-semaphore-01779 ] Object 0: handle = 0x9fde6b0000000014, type = VK_OBJECT_TYPE_SEMAPHORE; | MessageID = 0x5717e75b | vkAcquireNextImageKHR(): Semaphore must not have any pending operations.
		The Vulkan spec states: If semaphore is not VK_NULL_HANDLE, it must not have any uncompleted signal or wait operations pending (https://vulkan.lunarg.com/doc/view/1.4.304.0/windows/1.4-extensions/vkspec.html#VUID-vkAcquireNextImageKHR-semaphore-01779) 
	*/


	//Acquire index of next swap chain image.
	vkResult = vkAcquireNextImageKHR(vkDevice,vkSwapchainKHR,UINT64_MAX,vkSemaphore_backbuffer,VK_NULL_HANDLE,&currentImageIndex);
	/*
	THIRD PARAMETER:
		- Waiting for swapchain to give us the image i.e UINT64_MAX nano seconds (3rd Parameter)
		- if vkAcquireNextImageKHR() could not get the image index within given timeout, then it will return VK_NOT_READY
		- UNIT64_MAX is waiting time for swapchain
	FOURTH PARAMETER:
		- Semaphore is not waiting for the Swapchain to give image,it is waiting for another queue to release the image held by another queue demanded by swapchain
		- As in previous lectures,
			- Semaphore is such a synchronization which is used for inter queue operation.
			- Device la device sathi thambaivtat for internal queue operations.
	FIFTH PARAMETER:
		- Fence related.(Whole host la thmabvaicha ka Device sathi)
	Red Book Important:-
		- You need to use Semaphore or Fence, exclusively but using Semaphore and fence are not recommended in performance intensive situations.
	*/
	if(VK_SUCCESS != vkResult)
	{
		if(VK_ERROR_OUT_OF_DATE_KHR == vkResult || VK_SUBOPTIMAL_KHR == vkResult)
		{
			Resize(winWidth,winHeight);
		}
		else
		{
			fprintf(gpFile,"Display():- vkAcquireNextImageKHR():- Failed!!");
			return vkResult;
		}
	}

	//Use fence to allow host to wait for completion of execution of previous command buffers.
	vkResult = vkWaitForFences(vkDevice,1,&vkFence_array[currentImageIndex],VK_TRUE,UINT64_MAX);
	/*SECOND PARAMETER:-
		- 3 or 4 in android vkFence_array.
		- It is for how much fence to wait, currently only 1 so one.
	  FOURTH PARAMETER:-
	  	- Wait for completion of all fences to get signaled in array of fences, so VK_TRUE we gave.
	  	- if in given array, any one gets signaled , then return asynchronous, there return VK_FALSE is used.
	  FIFTH PARAMETER:-
	  	- 
	*/

	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile,"Display():- vkWaitForFences():- Failed!!");
		return vkResult;
	}

	//Now make fences ready for the execution of next command buffer

	vkResult = vkResetFences(vkDevice,1,&vkFence_array[currentImageIndex]);

	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile,"Display():- vkResetFences():- Failed!!");
		return vkResult;
	}

	//One of the member of VkSubmitInfo structure requires array of pipeline stages, we have only one of completion of color attachment output
	//still we need one member array.

	const VkPipelineStageFlags waitDstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;

	//declare memset and initialize VkSubmitInfo Structure
	VkSubmitInfo vkSubmitInfo;

	memset((void *)&vkSubmitInfo,0,sizeof(VkSubmitInfo));

	vkSubmitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	vkSubmitInfo.pNext = NULL;
	vkSubmitInfo.pWaitDstStageMask = &waitDstStageMask;
	vkSubmitInfo.waitSemaphoreCount = 1;
	vkSubmitInfo.pWaitSemaphores = &vkSemaphore_backbuffer;
	vkSubmitInfo.commandBufferCount = 1;
	vkSubmitInfo.pCommandBuffers = &vkCommandBuffer_array[currentImageIndex];
	vkSubmitInfo.signalSemaphoreCount = 1;
	vkSubmitInfo.pSignalSemaphores = &vkSemaphore_rendercomplete;

	//Now submit above work to the queue
	vkResult = vkQueueSubmit(vkQueue,1,&vkSubmitInfo,vkFence_array[currentImageIndex]);

	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile,"Display():- VkQueueSubmit():- Failed!!");
		return vkResult;
	}

	//We are going to present the rendered image after declaring, and initializing VkPresentInfoKHR Structure

	VkPresentInfoKHR vkPresentInfoKHR;

	memset((void *)&vkPresentInfoKHR,0,sizeof(VkPresentInfoKHR));

	vkPresentInfoKHR.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
	vkPresentInfoKHR.pNext = NULL;
	vkPresentInfoKHR.swapchainCount = 1;
	vkPresentInfoKHR.pSwapchains = &vkSwapchainKHR;
	vkPresentInfoKHR.pImageIndices = &currentImageIndex;
	vkPresentInfoKHR.waitSemaphoreCount = 1;
	vkPresentInfoKHR.pWaitSemaphores = &vkSemaphore_rendercomplete;

	vkResult = vkQueuePresentKHR(vkQueue,&vkPresentInfoKHR);
	if(VK_SUCCESS != vkResult)
	{
		if(VK_ERROR_OUT_OF_DATE_KHR == vkResult || VK_SUBOPTIMAL_KHR == vkResult)
		{
			Resize(winWidth,winHeight);
		}
		else
		{
			fprintf(gpFile,"Display():- vkQueuePresentKHR():- Failed!!");
			return vkResult;
		}
	}

	updateUniformBuffer();
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile,"Display():- updateUniformBuffer():- Failed!!");
		return vkResult;
	}
	
	vkDeviceWaitIdle(vkDevice);//USECASE 1
	return vkResult;
}

void Update(void)
{
	angle = angle + 0.11f;
	if(360.0f<=angle)
	{
		angle = 360.0f;
	}

}

VkResult Resize(int width, int height) 
{
	VkResult vkResult = VK_SUCCESS;
	
	//Function declarations
	VkResult createSwapchain(VkBool32);
	VkResult createImagesAndImageViews(void);
	VkResult createRenderPass(void);
	VkResult createPipelineLayout(void);
	VkResult createPipeline(void);
	VkResult createFrameBuffers(void);
	VkResult createCommandBuffers(void);
	VkResult buildCommandBuffers(void);


    VkResult createDescriptorPool(void);//my specific
	VkResult createDescriptorSet(void);//my specific


	//Code
	if (0 >= height)
	{
			height = 1;
	}

	//check the bInitialized variable
	if(FALSE == bInitialized)
	{
		fprintf(gpFile, "Resize():- Initialization yet not completed or failed\n");
		vkResult = VK_ERROR_INITIALIZATION_FAILED;
		return vkResult;
	}

	//As recreation of Swap chain is needed we are going to repeat many steps of initialize() again, hence set bInitialized = FALSE again.
	bInitialized = FALSE;

	//Set global WIN_WIDTH and WIN_HEIGHT vari
	winWidth =  width;
	winHeight = height;

	//Wait for device to complete in hand task
	 if (vkDevice) 
	 {
        vkDeviceWaitIdle(vkDevice);
        fprintf(gpFile, "Resize():-vkDeviceWaitIdle() is Done!!\n");
     }

     //Check presence of Swap chain
     if(VK_NULL_HANDLE == vkSwapchainKHR)
     {
     	fprintf(gpFile, "Resize():-Swapchain is already NULL. Cannot proceed..\n");
    	vkResult = VK_ERROR_INITIALIZATION_FAILED;
		return vkResult;
     }

     //Destroy Frame Buffers
   	for(uint32_t i =0;i < swapChainImageCount; i++)
	{
		vkDestroyFramebuffer(vkDevice,vkFrameBuffer_array[i],NULL);
	}

	if(vkFrameBuffer_array)
	{
		free(vkFrameBuffer_array);
		vkFrameBuffer_array=NULL;
		fprintf(gpFile, "Resize():-vkFrameBuffer_array() free \n");	
	}

	//Destroy Command Buffers
	for(uint32_t i = 0; i < swapChainImageCount; i++)
	{
		vkFreeCommandBuffers(vkDevice,vkCommandPool,1,&vkCommandBuffer_array[i]);
		fprintf(gpFile, "Resize():-vkFreeCommandBuffers() succeeded!! at iteration %d \n",i);
	}

	if(vkCommandBuffer_array)
	{
		free(vkCommandBuffer_array);
		vkCommandBuffer_array = NULL;
		fprintf(gpFile, "Resize():- vkCommandBuffer_array free \n");
	}

	//Destroy Pipeline
	if(vkPipeline)
	{
		vkDestroyPipeline(vkDevice,vkPipeline,NULL);
		vkPipeline= VK_NULL_HANDLE;
		fprintf(gpFile, "UnInitialize():-vkDestroyPipeline() free \n");	
	}

	//Destroy Pipeline Layout
	if(vkPipelineLayout)
	{
		vkDestroyPipelineLayout(vkDevice,vkPipelineLayout,NULL);
		vkPipelineLayout = VK_NULL_HANDLE;
		fprintf(gpFile, "Resize():-vkDestroyPipelineLayout() free \n");	
	}

    //Destroy RenderPass
	if(vkRenderPass)
	{
		vkDestroyRenderPass(vkDevice,vkRenderPass,NULL);
		vkRenderPass = VK_NULL_HANDLE;
		fprintf(gpFile, "Resize():-vkDestroyRenderPass() free \n");	
	}

	//Destroy descriptor pool
	//When descriptor POOL is destroyed , the descriptor set created by that pool get destroyed implicitly 
	if(vkDescriptorPool)
	{
		vkDestroyDescriptorPool(vkDevice,vkDescriptorPool,NULL);
		vkDescriptorPool = VK_NULL_HANDLE;
		vkDescriptorSet = VK_NULL_HANDLE;
	}

	
	//destroy depth image view
	if(vkImageView_depth)
	{
		vkDestroyImageView(vkDevice,vkImageView_depth,NULL);
		vkImageView_depth = VK_NULL_HANDLE;
		fprintf(gpFile, "Resize():-vkDestroyImageView() for vkImageView_depth succeeded!! \n");
	}	

	//destroy device memory for depth image.
	if(vkDeviceMemory_depth)
	{
		vkFreeMemory(vkDevice,vkDeviceMemory_depth,NULL);
		vkDeviceMemory_depth = VK_NULL_HANDLE;
		fprintf(gpFile, "Resize():-vkFreeMemory() for vkDeviceMemory_depth succeeded!! \n");
	}	

	//destroy depth image.
	if(vkImage_depth)
	{
		vkDestroyImage(vkDevice,vkImage_depth,NULL);
		vkImage_depth = VK_NULL_HANDLE;
		fprintf(gpFile, "Resize():-vkFreeMemory() for vkImage_depth succeeded!! \n");
	}	


	//Destroy Swap Chain Images and Swap Chain ImageView
	// for(uint32_t i = 0; i< swapChainImageCount;i++)
	// {
	// 	vkDestroyImage(vkDevice,swapChainImage_array[i],NULL);
	// 	fprintf(gpFile, "Resize():-vkDestroyImage() succeeded!! at iteration %d \n",i);
	// }
	
	//Step8:- free actual image array
	if(swapChainImage_array)
	{
		free(swapChainImage_array);
		swapChainImage_array = NULL;
		fprintf(gpFile, "Resize():- swapChainImage_array free \n");
	}


	//Step 9:Destroy Image views
	// for(uint32_t i =0;i < swapChainImageCount; i++)
	// {
	// 	vkDestroyImageView(vkDevice,swapChainImageViews_array[i],NULL);
	// 	fprintf(gpFile, "Resize():-vkDestroyImageView() succeeded!! at iteration %d \n",i);
	// }

	//Step10: free actual image view array
	if(swapChainImageViews_array)
	{
		free(swapChainImageViews_array);
		swapChainImageViews_array = NULL;
		fprintf(gpFile, "Resize():- swapChainImageViews_array free \n");
	}

    //Destroy Swap chain.

	if(vkSwapchainKHR)
	{
		vkDestroySwapchainKHR( vkDevice,vkSwapchainKHR,NULL);
		vkSwapchainKHR = VK_NULL_HANDLE;
		fprintf(gpFile, "Resize():-vkDestroySwapchainKHR() is Done!!\n"); 
	}

	//RECREATE FOR RESIZE

	vkResult = createSwapchain(VK_FALSE);
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "Resize():-createSwapchain() is failed (%d)\n",vkResult);
		vkResult = VK_ERROR_INITIALIZATION_FAILED; // return hardcoded failure.
	 	return vkResult;
	}
	

	//create Vulkan images and image views
	vkResult = createImagesAndImageViews();
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "Resize():-createImagesAndImageViews() is failed (%d)\n",vkResult);
	 	return vkResult;
	}

	//Create Render Pass
	vkResult = createRenderPass();
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "Resize():-createRenderPass() is failed (%d)\n",vkResult);
	 	return vkResult;
	}

	//Create Pipeline Layout
	vkResult = createPipelineLayout();
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "Resize():-createPipelineLayout() is failed (%d)\n",vkResult);
	 	return vkResult;
	}

	//Create Pipeline
	vkResult = createPipeline();
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "Resize():-createPipeline() is failed (%d)\n",vkResult);
	 	return vkResult;
	}


	//Create Frame Buffers
	vkResult = createFrameBuffers();
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "Resize():-createFrameBuffer() is failed (%d)\n",vkResult);
	 	return vkResult;
	}
	
	//Create Command Buffers
	vkResult = createCommandBuffers();
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "Resize():-createCommandBuffers() is failed (%d)\n",vkResult);
	 	return vkResult;
	}

	//my specific
	createDescriptorPool();//my specific
	createDescriptorSet();//my specific

	
	//Create Command Buffers
	vkResult = buildCommandBuffers();
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "Initialize():-buildCommandBuffers() is failed (%d)\n",vkResult);
	 	return vkResult;
	}


	bInitialized = TRUE;

	return vkResult;
}

void UnInitialize(void)
{
	if (TRUE == gbFullscreen)
	{
		dwStyle = GetWindowLong(gHwnd, GWL_STYLE);
		SetWindowLong(gHwnd, GWL_STYLE, (dwStyle | WS_OVERLAPPEDWINDOW));
		SetWindowPlacement(gHwnd, &wpPrev);
		SetWindowPos(gHwnd, HWND_TOP, 0, 0, 0, 0, 
			SWP_NOMOVE | SWP_NOSIZE | SWP_NOOWNERZORDER | SWP_NOZORDER | SWP_FRAMECHANGED);
		ShowCursor(TRUE);
	}

	 if (vkDevice) {
        vkDeviceWaitIdle(vkDevice);
        fprintf(gpFile, "UnInitialize():-vkDeviceWaitIdle() is Done!!\n");
    }

	if (gHwnd)
	{
		DestroyWindow(gHwnd);
		gHwnd = NULL;
	}

	//destroy swapch
	if(vkSwapchainKHR)
	{
		vkDestroySwapchainKHR( vkDevice,vkSwapchainKHR,NULL);
		vkSwapchainKHR = VK_NULL_HANDLE;
		fprintf(gpFile, "UnInitialize():-vkDestroySwapchainKHR() is Done!!\n"); 
	}
	

	for(uint32_t i = 0; i < swapChainImageCount; i++)
	{
		vkFreeCommandBuffers(vkDevice,vkCommandPool,1,&vkCommandBuffer_array[i]);
		fprintf(gpFile, "UnInitialize():-vkFreeCommandBuffers() succeeded!! at iteration %d \n",i);
	}

	if(vkCommandBuffer_array)
	{
		free(vkCommandBuffer_array);
		vkCommandBuffer_array = NULL;
		fprintf(gpFile, "UnInitialize():- vkCommandBuffer_array free \n");
	}

	//DestroyCommandPool
	if(vkCommandPool)
	{
		vkDestroyCommandPool(vkDevice,vkCommandPool,NULL);
		vkCommandPool = VK_NULL_HANDLE;
		fprintf(gpFile, "UnInitialize():-vkDestroyCommandPool() free \n");
	}

	//destroy depth image view
	if(vkImageView_depth)
	{
		vkDestroyImageView(vkDevice,vkImageView_depth,NULL);
		vkImageView_depth = VK_NULL_HANDLE;
		fprintf(gpFile, "UnInitialize():-vkDestroyImageView() for vkImageView_depth succeeded!! \n");
	}	

	//destroy device memory for depth image.
	if(vkDeviceMemory_depth)
	{
		vkFreeMemory(vkDevice,vkDeviceMemory_depth,NULL);
		vkDeviceMemory_depth = VK_NULL_HANDLE;
		fprintf(gpFile, "UnInitialize():-vkFreeMemory() for vkDeviceMemory_depth succeeded!! \n");
	}	

	//destroy depth image.
	if(vkImage_depth)
	{
		vkDestroyImage(vkDevice,vkImage_depth,NULL);
		vkImage_depth = VK_NULL_HANDLE;
		fprintf(gpFile, "UnInitialize():-vkFreeMemory() for vkImage_depth succeeded!! \n");
	}	

	if(vkShaderModule_vertex_shader)
	{
		vkDestroyShaderModule(vkDevice,vkShaderModule_vertex_shader,NULL);
		vkShaderModule_vertex_shader = VK_NULL_HANDLE;
		fprintf(gpFile, "UnInitialize():-VkDestroyShaderModule() free for vertex shader\n");	
	}

	if(vkShaderModule_fragment_shader)
	{
		vkDestroyShaderModule(vkDevice,vkShaderModule_fragment_shader,NULL);
		vkShaderModule_fragment_shader = VK_NULL_HANDLE;
		fprintf(gpFile, "UnInitialize():-VkDestroyShaderModule() free for fragment shader\n");	
	}

	//Destroy uniform Buffer
	if(uniformData.vkBuffer)
	{
		vkDestroyBuffer(vkDevice,uniformData.vkBuffer,NULL);
		uniformData.vkBuffer = VK_NULL_HANDLE;
		fprintf(gpFile, "UnInitialize():-vkDestroyBuffer() free for uniformData vkBuffer\n");
	}

	if(uniformData.vkDeviceMemory)
	{
		vkFreeMemory(vkDevice,uniformData.vkDeviceMemory,NULL);
		uniformData.vkDeviceMemory = VK_NULL_HANDLE;
		fprintf(gpFile, "UnInitialize():-vkFreeMemory() free for uniformData vkDeviceMemory\n");
	}

		//textuire related
	if(vkSampler_texture)
	{
		vkDestroySampler(vkDevice,vkSampler_texture,NULL);
		vkSampler_texture = VK_NULL_HANDLE;
		fprintf(gpFile, "UnInitialize():-vkDestroySampler() free for vkSampler_texture \n");
	}

	if(vkImageView_texture)
	{
		vkDestroyImageView(vkDevice,vkImageView_texture,NULL);
		vkImageView_texture = VK_NULL_HANDLE;
		fprintf(gpFile, "UnInitialize():-vkDestroyImageView() free for vkImageView_texture\n");
	}

	if(vkDeviceMemory_texture)
	{
		vkFreeMemory(vkDevice,vkDeviceMemory_texture,NULL);
		vkDeviceMemory_texture = VK_NULL_HANDLE;
		fprintf(gpFile, "UnInitialize():-vkFreeMemory() free for vkDeviceMemory_texture\n");
	}

	if(vkImage_texture)
	{
		vkDestroyImage(vkDevice,vkImage_texture,NULL);
		vkImage_texture = VK_NULL_HANDLE;
		fprintf(gpFile, "UnInitialize():-vkFreeMemory() free for vkImage_texture\n");
	}

	//free color buffer
	if(vertexData_texcoord.vkDeviceMemory)
	{
		vkFreeMemory(vkDevice,vertexData_texcoord.vkDeviceMemory,NULL);
		vertexData_texcoord.vkDeviceMemory = VK_NULL_HANDLE;
		fprintf(gpFile, "UnInitialize():-vkFreeMemory() free for vertexData_texcoord vkDeviceMemory\n");
	}

	if(vertexData_texcoord.vkBuffer)
	{
		vkDestroyBuffer(vkDevice,vertexData_texcoord.vkBuffer,NULL);
		vertexData_texcoord.vkBuffer = VK_NULL_HANDLE;
		fprintf(gpFile, "UnInitialize():-vkDestroyBuffer() free for vertexData_texcoord vkBuffer\n");
	}

	if(vertexData_position.vkBuffer)
	{
		vkDestroyBuffer(vkDevice,vertexData_position.vkBuffer,NULL);
		vertexData_position.vkBuffer = VK_NULL_HANDLE;
		fprintf(gpFile, "UnInitialize():-vkDestroyBuffer() free for vertexData_position vkBuffer\n");
	}


	if(vertexData_position.vkDeviceMemory)
	{
		vkFreeMemory(vkDevice,vertexData_position.vkDeviceMemory,NULL);
		vertexData_position.vkDeviceMemory = VK_NULL_HANDLE;
		fprintf(gpFile, "UnInitialize():-vkFreeMemory() free for vertexData_position vkDeviceMemory\n");
	}

	if(vertexData_normal.vkDeviceMemory)
	{
		vkFreeMemory(vkDevice,vertexData_normal.vkDeviceMemory,NULL);
		vertexData_normal.vkDeviceMemory = VK_NULL_HANDLE;
		fprintf(gpFile, "UnInitialize():-vkFreeMemory() free for vertexData_normal vkDeviceMemory\n");
	}

	if(vertexData_normal.vkBuffer)
	{
		vkDestroyBuffer(vkDevice,vertexData_normal.vkBuffer,NULL);
		vertexData_normal.vkBuffer = VK_NULL_HANDLE;
		fprintf(gpFile, "UnInitialize():-vkDestroyBuffer() free for vertexData_normal vkBuffer\n");
	}

	
	if(vkPipelineLayout)
	{
		vkDestroyPipelineLayout(vkDevice,vkPipelineLayout,NULL);
		vkPipelineLayout = VK_NULL_HANDLE;
		fprintf(gpFile, "UnInitialize():-vkDestroyPipelineLayout() free \n");	
	}


	if(vkDescriptorSetLayout)
	{
		vkDestroyDescriptorSetLayout(vkDevice,vkDescriptorSetLayout,NULL);
		vkDescriptorSetLayout = VK_NULL_HANDLE;
		fprintf(gpFile, "UnInitialize():-vkDestroyDescriptorSetLayout() free \n");	
	}


	if(vkPipeline)
	{
		vkDestroyPipeline(vkDevice,vkPipeline,NULL);
		vkPipeline= VK_NULL_HANDLE;
		fprintf(gpFile, "UnInitialize():-vkDestroyPipeline() free \n");	
	}

	if(vkRenderPass)
	{
		vkDestroyRenderPass(vkDevice,vkRenderPass,NULL);
		vkRenderPass = VK_NULL_HANDLE;
		fprintf(gpFile, "UnInitialize():-vkDestroyRenderPass() free \n");	
	}

	for(uint32_t i =0;i < swapChainImageCount; i++)
	{
		vkDestroyFence(vkDevice,vkFence_array[i],NULL);
	}

	if(vkFence_array)
	{
		free(vkFence_array);
		vkFence_array=NULL;
		fprintf(gpFile, "UnInitialize():-vkFence_array() free \n");	
	}


	if(vkSemaphore_rendercomplete)
	{
		vkDestroySemaphore(vkDevice,vkSemaphore_rendercomplete,NULL);
		vkSemaphore_rendercomplete = VK_NULL_HANDLE;
		fprintf(gpFile, "UnInitialize():- vkDestroySemaphore() free \n");
	}
	
	if(vkSemaphore_backbuffer)
	{
		vkDestroySemaphore(vkDevice,vkSemaphore_backbuffer,NULL);
		vkSemaphore_backbuffer = VK_NULL_HANDLE;
		fprintf(gpFile, "UnInitialize():- vkDestroySemaphore() free \n");
	}

	//Step7:- free swapchain images
	// for(uint32_t i = 0; i< swapChainImageCount;i++)
	// {
	// 	vkDestroyImage(vkDevice,swapChainImage_array[i],NULL);
	// 	fprintf(gpFile, "UnInitialize():-vkDestroyImage() succeeded!! at iteration %d \n",i);
	// }
	

	if(swapChainImage_array)
	{
		free(swapChainImage_array);
		swapChainImage_array = NULL;
		fprintf(gpFile, "UnInitialize():- swapChainImage_array free \n");
	}

	for(uint32_t i =0;i < swapChainImageCount; i++)
	{
		vkDestroyFramebuffer(vkDevice,vkFrameBuffer_array[i],NULL);
	}

	if(vkFrameBuffer_array)
	{
		free(vkFrameBuffer_array);
		vkFrameBuffer_array=NULL;
		fprintf(gpFile, "UnInitialize():-vkFrameBuffer_array() free \n");	
	}

	//Step 9:Destroy Image views
	// for(uint32_t i =0;i < swapChainImageCount; i++)
	// {
	// 	vkDestroyImageView(vkDevice,swapChainImageViews_array[i],NULL);
	// 	fprintf(gpFile, "UnInitialize():-vkDestroyImageView() succeeded!! at iteration %d \n",i);
	// }

	//Step10: free actual image view array
	if(swapChainImageViews_array)
	{
		free(swapChainImageViews_array);
		swapChainImageViews_array = NULL;
		fprintf(gpFile, "UnInitialize():- swapChainImageViews_array free \n");
	}



	//Destroy vulkan device
	if(vkDevice)
	{
		//vkDeviceWaitIdle(vkDevice);//synchronization.
		//fprintf(gpFile, "UnInitialize():-vkDeviceWaitIdle() is Done!!\n");
		//vkDestroyDevice(vkDevice,NULL);// Gives validation error.
		vkDevice = VK_NULL_HANDLE;
		//fprintf(gpFile, "UnInitialize():-vkDestroyDevice() succeeded!!\n");
	}


	//No need to destroy/uninitialize() device Queue

	// No need to destroy selected physical device.
	if (vkSurfaceKHR)
	{
		vkDestroySurfaceKHR(vkInstance,vkSurfaceKHR,NULL);
		vkSurfaceKHR = VK_NULL_HANDLE;
		fprintf(gpFile, "UnInitialize():-vkDestroySurfaceKHR() succeeded!!\n");
	}

	if(vkDebugReportCallbackEXT && vkDestroyDebugReportCallbackEXT_fnptr)
	{
		vkDestroyDebugReportCallbackEXT_fnptr(vkInstance,vkDebugReportCallbackEXT,NULL);
		vkDebugReportCallbackEXT = VK_NULL_HANDLE;
		vkDestroyDebugReportCallbackEXT_fnptr = NULL;
		fprintf(gpFile, "UnInitialize():-vkDestroyDebugReportCallbackEXT_fnptr() succeeded!!\n");
	}

	//Destroy Vulkan Instance
	if(vkInstance)
	{
		vkDestroyInstance(vkInstance,NULL);// second parameter is memory allocator.
		vkInstance = VK_NULL_HANDLE;
		fprintf(gpFile, "UnInitialize():-VkDestroyInstance() succeeded!!\n");
	}

	if (gpFile)
	{
		fprintf(gpFile, "UnInitialize():-Log file is closed successfully!!!\n");
		fclose(gpFile);
		gpFile = NULL;
	}

}

//Defination of Vulkan related functions
VkResult createVulkanInstance(void)
{
	//Function declarations
	VkResult fillInstanceExtensionNames(void);

	VkResult fillValidationLayersNames(void); //validation related
	VkResult createValidationCallbackFunction(void); //validation related

	//Variable declarations
	VkResult vkResult = VK_SUCCESS;

	//Code
	vkResult = fillInstanceExtensionNames();
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createVulkanInstance():-fillInstanceExtensionNames() is failed\n");
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createVulkanInstance():-fillInstanceExtensionNames() succeeded\n");
	}

	if(TRUE == bValidation )
	{
		//fillValidationLayersNames
		vkResult = fillValidationLayersNames();
		if (VK_SUCCESS != vkResult)
		{
			fprintf(gpFile, "createVulkanInstance():-fillValidationLayersNames() is failed\n");
			return vkResult;
		}
		else
		{
			fprintf(gpFile, "createVulkanInstance():-fillValidationLayersNames() succeeded\n");
		}
	}

	

	//Step 2 : Initialize

	VkApplicationInfo vkApplicationInfo ;
	memset((void *)&vkApplicationInfo,0,sizeof(VkApplicationInfo));

	vkApplicationInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
	vkApplicationInfo.pNext = NULL; //can be used as linkedlist. 
	vkApplicationInfo.pApplicationName = gpSzAppName; //used for engine,if developed?
	vkApplicationInfo.applicationVersion = 1; //used for engine,if developed?
	vkApplicationInfo.pEngineName = gpSzAppName;//used for engine,if developed?
	vkApplicationInfo.engineVersion = 1; //used for engine,if developed?
	vkApplicationInfo.apiVersion = VK_API_VERSION_1_4; //Important parameter.

	//Step 3 : Initialize struct VkInstanceCreateInfo by using information from step 1 and step 2
	VkInstanceCreateInfo vkInstanceCreateInfo;
	memset((void *)&vkInstanceCreateInfo,0,sizeof(VkInstanceCreateInfo));
	vkInstanceCreateInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
	vkInstanceCreateInfo.pNext = NULL;
	vkInstanceCreateInfo.pApplicationInfo = &vkApplicationInfo;
	vkInstanceCreateInfo.enabledExtensionCount = enabledInstanceExtensionCount;
	vkInstanceCreateInfo.ppEnabledExtensionNames = enabledInstanceExtensionNames_array;

	if(TRUE == bValidation )
	{
		vkInstanceCreateInfo.enabledLayerCount = enabledValidationLayerCount;
		vkInstanceCreateInfo.ppEnabledLayerNames = enabledValidationLayerNames_array;
	}
	else
	{
		vkInstanceCreateInfo.enabledLayerCount = 0;
		vkInstanceCreateInfo.ppEnabledLayerNames = NULL;
	}

	//Step 4 : Call VkCreateInstance function to get VkInstance in a global variable and do error checking.
	vkResult = vkCreateInstance(&vkInstanceCreateInfo,NULL,&vkInstance);
	//Second Parameter:--if we are using our own memory allocater then we give address of that function, but we want to use Vulkan's so NULL
	if(VK_ERROR_INCOMPATIBLE_DRIVER == vkResult)
	{
		fprintf(gpFile, "createVulkanInstance():-VkCreateInstance() failed due to incompatible driver (%d)\n",vkResult);
		return vkResult;
	}
	else if(VK_ERROR_EXTENSION_NOT_PRESENT == vkResult)
	{
		fprintf(gpFile, "createVulkanInstance():-VkCreateInstance() failed due to required extension not present (%d)\n",vkResult);
		return vkResult;
	}
	else if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createVulkanInstance():-VkCreateInstance() failed due to unknown reason (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createVulkanInstance():-VkCreateInstance() succeeded\n");	
	}

	//do for validation callbacks	
	if(TRUE == bValidation )
	{
		vkResult = createValidationCallbackFunction();
		if (VK_SUCCESS != vkResult)
		{
			fprintf(gpFile, "createVulkanInstance():-createValidationCallbackFunction() is failed\n");
			return vkResult;
		}
		else
		{
			fprintf(gpFile, "createVulkanInstance():-createValidationCallbackFunction() succeeded\n");
		}
	}

	//Step 5 : in uninitialzie to destroy VkInstance.

	return vkResult;
}

VkResult fillInstanceExtensionNames(void)
{
	//Variable declaration
	VkResult vkResult = VK_SUCCESS;

	//Step1 : Find how many instance extensions are supported by Vulkan Driver of this version and keep it in local variable.
	uint32_t instanceExtensionCount = 0;

	vkResult = vkEnumerateInstanceExtensionProperties(NULL,&instanceExtensionCount,NULL);
	//first-> we give EXTENSIONS 
	//second-> count
	//third-> Instance extension names 
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "fillInstanceExtensionNames():-First call to vkEnumerateInstanceExtensionProperties() is failed\n");
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "fillInstanceExtensionNames():-First call to vkEnumerateInstanceExtensionProperties() succeeded\n");
	}

	//Step 2 : Allocate and fill struct "VkExtensionProperties" array corresponding to above count
	VkExtensionProperties* vkExtensionProperties_array = NULL;

	vkExtensionProperties_array = (VkExtensionProperties *) malloc(sizeof(VkExtensionProperties)*instanceExtensionCount);
	//error checking for malloc..

	vkResult = vkEnumerateInstanceExtensionProperties(NULL,&instanceExtensionCount,vkExtensionProperties_array);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "fillInstanceExtensionNames():-Second call to vkEnumerateInstanceExtensionProperties() is failed\n");
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "fillInstanceExtensionNames():-Second call to vkEnumerateInstanceExtensionProperties() succeeded\n");
	}


	//Step 3 : Fill and display a local string array of entension names obtained from VkExtension Properties array.
	char **instanceExtensionNames_array = NULL;

	instanceExtensionNames_array = (char **)malloc(sizeof(char *)*instanceExtensionCount);
	//error checking for malloc // assert macro can be used later (cpp)

	for (uint32_t i = 0; i < instanceExtensionCount; i++)
	{
		instanceExtensionNames_array[i] = (char *) malloc(sizeof(char)*strlen(vkExtensionProperties_array[i].extensionName)+1);
		memcpy(instanceExtensionNames_array[i],vkExtensionProperties_array[i].extensionName,strlen(vkExtensionProperties_array[i].extensionName)+1);
		fprintf(gpFile, "fillInstanceExtensionNames():- Vulkan Instance Extension Name = %s\n",instanceExtensionNames_array[i]);
	}

	//Step 4 : As not required here onwards free VkExtensionProperties
	free(vkExtensionProperties_array);
	//free error checking..
	vkExtensionProperties_array = NULL;

	//Step 5 : Find whether above extension names contain our required two extensions
	//			1 ->  VK_KHR_SURFACE_EXTENSION_NAME
	//			2 ->  VK_KHR_WIN32_SURFACE_EXTENSION_NAME
	//	accordingly set two global variables
	//	required extension count
	//	required extension name array
	VkBool32 vulkanSurfaceExtensionFound = VK_FALSE;
	VkBool32 win32SurfaceExtensionFound = VK_FALSE;
	VkBool32 debugReportExtensionFound = VK_FALSE;

	for (uint32_t i = 0 ; i < instanceExtensionCount; i++)
	{
		if(0 == strcmp(instanceExtensionNames_array[i],VK_KHR_SURFACE_EXTENSION_NAME))
		{
			vulkanSurfaceExtensionFound = VK_TRUE;
			enabledInstanceExtensionNames_array[enabledInstanceExtensionCount++] = VK_KHR_SURFACE_EXTENSION_NAME;
		}

		if(0 == strcmp(instanceExtensionNames_array[i],VK_KHR_WIN32_SURFACE_EXTENSION_NAME))
		{
			win32SurfaceExtensionFound = VK_TRUE;
			enabledInstanceExtensionNames_array[enabledInstanceExtensionCount++] = VK_KHR_WIN32_SURFACE_EXTENSION_NAME;
		}
	
		if(0 == strcmp(instanceExtensionNames_array[i],VK_EXT_DEBUG_REPORT_EXTENSION_NAME))
		{
			debugReportExtensionFound = VK_TRUE;
			if(TRUE == bValidation)
			{
				enabledInstanceExtensionNames_array[enabledInstanceExtensionCount++] = VK_EXT_DEBUG_REPORT_EXTENSION_NAME;
			}
			else
			{
				//array will not have entry of VK_EXT_DEBUG_REPORT_EXTENSION_NAME
			}

		}

	}

	//Step 6 : As not needed hence forth, free the local strings array.
	for (uint32_t i = 0 ; i < instanceExtensionCount; i++)
	{
			free(instanceExtensionNames_array[i]);
			//error checking needed
	}
	free(instanceExtensionNames_array);
	//error checking needed
	instanceExtensionNames_array = NULL;

	// Step 7 : Print whether our vulkan driver supports our required extensions names supported or not
	if(VK_FALSE == vulkanSurfaceExtensionFound)
	{
		vkResult = VK_ERROR_INITIALIZATION_FAILED; // return hardcoded failure.
		fprintf(gpFile, "fillInstanceExtensionNames():-VK_KHR_SURFACE_EXTENSION_NAME not found.\n");
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "fillInstanceExtensionNames():-VK_KHR_SURFACE_EXTENSION_NAME found.\n");
	}

	if(VK_FALSE == win32SurfaceExtensionFound)
	{
		vkResult = VK_ERROR_INITIALIZATION_FAILED;
		fprintf(gpFile, "fillInstanceExtensionNames():-VK_KHR_WIN32_SURFACE_EXTENSION_NAME not found \n");
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "fillInstanceExtensionNames():-VK_KHR_WIN32_SURFACE_EXTENSION_NAME found.\n");
	}

	if(VK_FALSE == debugReportExtensionFound)
	{
		if(TRUE == bValidation)
		{
			vkResult = VK_ERROR_INITIALIZATION_FAILED;
			fprintf(gpFile, "fillInstanceExtensionNames():-Validation is ON, but required VK_EXT_DEBUG_REPORT_EXTENSION_NAME not supported \n");	
			return vkResult;
		}
		else
		{
			fprintf(gpFile, "fillInstanceExtensionNames():-Validation is OFF, but required VK_EXT_DEBUG_REPORT_EXTENSION_NAME not supported \n");	
		}
	}
	else
	{
		if(TRUE == bValidation)
		{
			fprintf(gpFile, "fillInstanceExtensionNames():-Validation is ON and VK_EXT_DEBUG_REPORT_EXTENSION_NAME is supported.\n");
		}
		else
		{
			fprintf(gpFile, "fillInstanceExtensionNames():-Validation is OFF and VK_EXT_DEBUG_REPORT_EXTENSION_NAME is supported.\n");
		}
	}

	// Step 8 : Print only supported(enabled) extension names.

	for(uint32_t i = 0; i < enabledInstanceExtensionCount ; i++)
	{
		fprintf(gpFile, "fillInstanceExtensionNames():-Enabled Vulkan Instance Extension Name = %s\n",enabledInstanceExtensionNames_array[i]);
	}

	return vkResult;
}

VkResult fillValidationLayersNames(void)
{
	VkResult vkResult = VK_SUCCESS;

	uint32_t validationLayerCount = 0;

	vkResult = vkEnumerateInstanceLayerProperties(&validationLayerCount,NULL);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "fillValidationLayersNames():-First call to vkEnumerateInstanceLayerProperties() is failed\n");
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "fillValidationLayersNames():-First call to vkEnumerateInstanceLayerProperties() succeeded\n");
	}

	VkLayerProperties* vkLayerProperties_array = NULL;

	vkLayerProperties_array = (VkLayerProperties *) malloc(sizeof(VkLayerProperties)*validationLayerCount);
	//error checking for malloc..

	vkResult = vkEnumerateInstanceLayerProperties(&validationLayerCount,vkLayerProperties_array);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "fillValidationLayersNames():-Second call to vkEnumerateInstanceLayerProperties() is failed\n");
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "fillValidationLayersNames():-Second call to vkEnumerateInstanceLayerProperties() succeeded\n");
	}

	char **validationLayerNames_array = NULL;

	validationLayerNames_array = (char **)malloc(sizeof(char *)*validationLayerCount);
	//error checking for malloc // assert macro can be used later (cpp)

	for (uint32_t i = 0; i < validationLayerCount; i++)
	{
		validationLayerNames_array[i] = (char *) malloc(sizeof(char)*strlen(vkLayerProperties_array[i].layerName)+1);
		memcpy(validationLayerNames_array[i],vkLayerProperties_array[i].layerName,strlen(vkLayerProperties_array[i].layerName)+1);
		fprintf(gpFile, "fillValidationLayersNames():- Vulkan Validation Layer Name = %s\n",validationLayerNames_array[i]);
	}

	//Step 4 : As not required here onwards free VkExtensionProperties
	free(vkLayerProperties_array);
	//free error checking..
	vkLayerProperties_array = NULL;

	VkBool32 validationLayerFound = VK_FALSE;

	for (uint32_t i = 0 ; i < validationLayerCount; i++)
	{
		if(0 == strcmp(validationLayerNames_array[i],"VK_LAYER_KHRONOS_validation"))
		{
			validationLayerFound = VK_TRUE;
			enabledValidationLayerNames_array[enabledValidationLayerCount++] = "VK_LAYER_KHRONOS_validation";
		}
	}

	for (uint32_t i = 0 ; i < validationLayerCount; i++)
	{
			free(validationLayerNames_array[i]);
			//error checking needed
	}
	free(validationLayerNames_array);
	//error checking needed
	validationLayerNames_array = NULL;

	// if(TRUE == bValidation)
	// {

	// }

	if(VK_FALSE == validationLayerFound)
	{
		vkResult = VK_ERROR_INITIALIZATION_FAILED; // return hardcoded failure.
		fprintf(gpFile, "fillValidationLayersNames():-VK_LAYER_KHRONOS_validation not supported.\n");
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "fillValidationLayersNames():-VK_LAYER_KHRONOS_validation supported.\n");
	}

	for(uint32_t i = 0; i < enabledValidationLayerCount ; i++)
	{
		fprintf(gpFile, "fillValidationLayersNames():-Enabled Vulkan Validation Layer Names = %s\n",enabledValidationLayerNames_array[i]);
	}

	return vkResult;
}

VkResult createValidationCallbackFunction(void)
{
	//function declaration
	VKAPI_ATTR VkBool32 VKAPI_CALL debugReportCallback(VkDebugReportFlagsEXT,VkDebugReportObjectTypeEXT,uint64_t,size_t,int32_t,const char *,const char *,void *);

	//variable declaration
	VkResult vkResult = VK_SUCCESS;
	PFN_vkCreateDebugReportCallbackEXT vkCreateDebugReportCallbackEXT_fnptr = NULL;
	//Get the required function pointers.

	vkCreateDebugReportCallbackEXT_fnptr = (PFN_vkCreateDebugReportCallbackEXT) vkGetInstanceProcAddr(vkInstance,"vkCreateDebugReportCallbackEXT");
	if(NULL == vkCreateDebugReportCallbackEXT_fnptr)
	{
		vkResult = VK_ERROR_INITIALIZATION_FAILED; // return hardcoded failure.
		fprintf(gpFile, "createValidationCallbackFunction():-vkGetInstanceProcAddr() failed to get function pointer for vkCreateDebugReportCallbackEXT.\n");
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createValidationCallbackFunction():-vkGetInstanceProcAddr() succeeded to get function pointer for vkCreateDebugReportCallbackEXT.\n");
	}

	vkDestroyDebugReportCallbackEXT_fnptr = (PFN_vkDestroyDebugReportCallbackEXT) vkGetInstanceProcAddr(vkInstance,"vkDestroyDebugReportCallbackEXT");
	if(NULL == vkDestroyDebugReportCallbackEXT_fnptr)
	{
		vkResult = VK_ERROR_INITIALIZATION_FAILED; // return hardcoded failure.
		fprintf(gpFile, "createValidationCallbackFunction():-vkGetInstanceProcAddr() failed to get function pointer for vkDestroyDebugReportCallbackEXT.\n");
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createValidationCallbackFunction():-vkGetInstanceProcAddr() succeeded to get function pointer for vkDestroyDebugReportCallbackEXT.\n");
	}

	//Get the Vulkan debug report callback object.
	VkDebugReportCallbackCreateInfoEXT vkDebugReportCallbackCreateInfoEXT;

	memset((void *)&vkDebugReportCallbackCreateInfoEXT,0,sizeof(VkDebugReportCallbackCreateInfoEXT));

	vkDebugReportCallbackCreateInfoEXT.sType = VK_STRUCTURE_TYPE_DEBUG_REPORT_CREATE_INFO_EXT;
	vkDebugReportCallbackCreateInfoEXT.pNext = NULL;
	vkDebugReportCallbackCreateInfoEXT.flags = VK_DEBUG_REPORT_ERROR_BIT_EXT | VK_DEBUG_REPORT_WARNING_BIT_EXT;
	vkDebugReportCallbackCreateInfoEXT.pfnCallback = debugReportCallback;
	vkDebugReportCallbackCreateInfoEXT.pUserData = NULL;

	vkResult = vkCreateDebugReportCallbackEXT_fnptr(vkInstance,&vkDebugReportCallbackCreateInfoEXT,NULL,&vkDebugReportCallbackEXT);
	if(VK_SUCCESS != vkResult)
	{
		vkResult = VK_ERROR_INITIALIZATION_FAILED; // return hardcoded failure.
		fprintf(gpFile, "createValidationCallbackFunction():-vkCreateDebugReportCallbackEXT_fnptr() failed.\n");
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createValidationCallbackFunction():-vkCreateDebugReportCallbackEXT_fnptr() succeeded.\n");
	}

	return vkResult;
}

VkResult getSupportedSurface(void)
{
	//Local result declaration
	VkResult vkResult = VK_SUCCESS;
	VkWin32SurfaceCreateInfoKHR vkWin32SurfaceCreateInfoKHR;
	memset((void *)&vkWin32SurfaceCreateInfoKHR,0,sizeof(VkWin32SurfaceCreateInfoKHR));

	vkWin32SurfaceCreateInfoKHR.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
	vkWin32SurfaceCreateInfoKHR.pNext = NULL;
	vkWin32SurfaceCreateInfoKHR.flags = 0 ;
	vkWin32SurfaceCreateInfoKHR.hinstance = (HINSTANCE)GetWindowLongPtr(gHwnd,GWLP_HINSTANCE) ;
	//Can be used like this as well = (HINSTANCE)GetModuleHandle(NULL);
	vkWin32SurfaceCreateInfoKHR.hwnd = gHwnd;
	
	vkResult = vkCreateWin32SurfaceKHR(vkInstance,&vkWin32SurfaceCreateInfoKHR,NULL,&vkSurfaceKHR);
	
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "getSupportedSurface():-vkCreateWin32SurfaceKHR() is failed\n");
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "getSupportedSurface():-vkCreateWin32SurfaceKHR() succeeded\n");
	}

	return vkResult;

}

VkResult getPhysicalDevice(void)
{
	//local variable
	VkResult vkResult = VK_SUCCESS;
	VkBool32 bFound = VK_FALSE;

	vkResult = vkEnumeratePhysicalDevices(vkInstance,&physicalDeviceCount,NULL);//3rd parameter later will be array
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "getPhysicalDevice():-First call to vkEnumeratePhysicalDevices() is failed (%d)\n",vkResult);
		return vkResult;
	}
	else if(0 == physicalDeviceCount)
	{
		fprintf(gpFile, "getPhysicalDevice():- vkEnumeratePhysicalDevices() resulted in physical devices count to 0 (%d)\n",vkResult);
		vkResult = VK_ERROR_INITIALIZATION_FAILED;
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "getPhysicalDevice():-First call to vkEnumeratePhysicalDevices() succeeded\n");
	}

	vkPhysicalDevice_array = (VkPhysicalDevice *)malloc(sizeof(VkPhysicalDevice) * physicalDeviceCount);
	//malloc error checking needed

	vkResult = vkEnumeratePhysicalDevices(vkInstance,&physicalDeviceCount, vkPhysicalDevice_array);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "getPhysicalDevice():-Second call to vkEnumeratePhysicalDevices() is failed (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "getPhysicalDevice():-Second call to vkEnumeratePhysicalDevices() succeeded\n");
	}

	for (uint32_t i = 0; i < physicalDeviceCount ; i++)
	{
		uint32_t queueCount = UINT32_MAX;

		vkGetPhysicalDeviceQueueFamilyProperties(vkPhysicalDevice_array[i],&queueCount,NULL);
		//if physical device present then it must support one queue family, so no error checking needed

		VkQueueFamilyProperties* vkQueueFamilyProperties_array = NULL;

		vkQueueFamilyProperties_array = (VkQueueFamilyProperties *)malloc(sizeof(VkQueueFamilyProperties)* queueCount);
		//malloc error checking needed.

		vkGetPhysicalDeviceQueueFamilyProperties(vkPhysicalDevice_array[i],&queueCount,vkQueueFamilyProperties_array);

		VkBool32* isQueueSurfaceSupported_array = NULL;

		isQueueSurfaceSupported_array = (VkBool32 *) malloc (sizeof(VkBool32)* queueCount);
		//malloc error checking needed.

		for( uint32_t j = 0; j < queueCount ; j++)
		{
			vkGetPhysicalDeviceSurfaceSupportKHR(vkPhysicalDevice_array[i],j,vkSurfaceKHR,&isQueueSurfaceSupported_array[j]);
		}

		for(uint32_t j = 0; j < queueCount ; j++)
		{
			if (vkQueueFamilyProperties_array[j].queueFlags & VK_QUEUE_GRAPHICS_BIT)
			{
				if( VK_TRUE == isQueueSurfaceSupported_array[j] )
				{
					vkPhysicalDevice_selected = vkPhysicalDevice_array[i];
					graphicsQueueFamilyNotation_selected = j;
					bFound = VK_TRUE;
				}
			}
		}
		if(isQueueSurfaceSupported_array)
		{
			free(isQueueSurfaceSupported_array);
			isQueueSurfaceSupported_array = NULL;
			fprintf(gpFile, "getPhysicalDevice():- succeeded to free isQueueSurfaceSupported_array\n");
		}
		if(vkQueueFamilyProperties_array)
		{
			free(vkQueueFamilyProperties_array);
			vkQueueFamilyProperties_array = NULL;
			fprintf(gpFile, "getPhysicalDevice():- succeeded to free vkQueueFamilyProperties_array\n");
		}

		if(VK_TRUE == bFound)
		{
			break;
		}
	}

	if(VK_TRUE == bFound)
	{
		fprintf(gpFile, "getPhysicalDevice():- succeeded to select required physical device with graphics enabled\n");
	}
	else
	{
		fprintf(gpFile, "getPhysicalDevice():- failed to obtained graphics supported physical device\n");
		if(vkPhysicalDevice_array)
		{
			free(vkPhysicalDevice_array);
			vkPhysicalDevice_array = NULL;
			fprintf(gpFile, "getPhysicalDevice():- succeeded to free vkPhysicalDevice_array\n");
		}
		vkResult = VK_ERROR_INITIALIZATION_FAILED;
		return vkResult;
	}

	memset((void *)&vkPhysicalDeviceMemoryProperties,0,sizeof(VkPhysicalDeviceMemoryProperties));
	
	vkGetPhysicalDeviceMemoryProperties(vkPhysicalDevice_selected,&vkPhysicalDeviceMemoryProperties);

	VkPhysicalDeviceFeatures vkPhysicalDeviceFeatures;
	memset((void *)&vkPhysicalDeviceFeatures,0, sizeof(VkPhysicalDeviceFeatures));

	vkGetPhysicalDeviceFeatures(vkPhysicalDevice_selected,&vkPhysicalDeviceFeatures);

	if (vkPhysicalDeviceFeatures.tessellationShader)
	{
		fprintf(gpFile, "getPhysicalDevice():- Selected physical device supports tessellation shader\n");
	}
	else
	{
		fprintf(gpFile, "getPhysicalDevice():- Selected physical device doesn't supports tessellation shader\n");
	}


	if (vkPhysicalDeviceFeatures.geometryShader)
	{
		fprintf(gpFile, "getPhysicalDevice():- Selected physical device supports geometry shader\n");
	}
	else
	{
		fprintf(gpFile, "getPhysicalDevice():- Selected physical device doesn't supports geometry shader\n");
	}

	return vkResult;
}


VkResult printVkInfo(void)
{
	VkResult vkResult = VK_SUCCESS;

	//Code
	fprintf(gpFile, "printVkInfo():- **********VULKAN INFORMATION**********\n");

	for(uint32_t i = 0 ; i < physicalDeviceCount ; i++)
	{
		VkPhysicalDeviceProperties vkPhysicalDeviceProperties;
		memset((void *)&vkPhysicalDeviceProperties,0,sizeof(VkPhysicalDeviceProperties));

		vkGetPhysicalDeviceProperties(vkPhysicalDevice_array[i],&vkPhysicalDeviceProperties);

		uint32_t majorVersion = VK_API_VERSION_MAJOR(vkPhysicalDeviceProperties.apiVersion);
		uint32_t minorVersion = VK_API_VERSION_MINOR(vkPhysicalDeviceProperties.apiVersion);
		uint32_t patchVersion = VK_API_VERSION_PATCH(vkPhysicalDeviceProperties.apiVersion);
		//VK_VERSION_MAJOR , VK_VERSION_MINOR , VK_VERSION_PATCH is deprecated now

		//API version
		fprintf(gpFile, "printVkInfo():- API Version = %d.%d.%d\n",majorVersion,minorVersion,patchVersion);

		//Device Name
		fprintf(gpFile, "printVkInfo():- Device Name = %s\n",vkPhysicalDeviceProperties.deviceName);

		//Device Type
		switch(vkPhysicalDeviceProperties.deviceType)
		{
			case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:
				fprintf(gpFile, "printVkInfo():- Device Type = Integrated GPU (iGPU)\n");
				break;
			case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:
				fprintf(gpFile, "printVkInfo():- Device Type = Discrete GPU (dGPU)\n");
				break;
			case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:
				fprintf(gpFile, "printVkInfo():- Device Type = Virtual GPU (vGPU)\n");
				break;
			case VK_PHYSICAL_DEVICE_TYPE_CPU:
				fprintf(gpFile, "printVkInfo():- Device Type = CPU\n");
				break;
			case VK_PHYSICAL_DEVICE_TYPE_OTHER:
				fprintf(gpFile, "printVkInfo():- Device Type = Other\n");
				break;
			default:
				fprintf(gpFile, "printVkInfo():- Device Type = UNKNOWN\n");
				break;
		}
		

		//Vendor Id
		fprintf(gpFile, "printVkInfo():- Vendor ID = 0x%04x\n",vkPhysicalDeviceProperties.vendorID);

		//Device Id
		fprintf(gpFile, "printVkInfo():- Device ID = 0x%04x\n",vkPhysicalDeviceProperties.deviceID);
	
	}

	//free global physical device array
	if(vkPhysicalDevice_array)
	{
		free(vkPhysicalDevice_array);
		vkPhysicalDevice_array = NULL;
		fprintf(gpFile, "printVkInfo():- succeeded to free vkPhysicalDevice_array\n");
	}

	return vkResult;
}

VkResult fillDeviceExtensionNames(void)
{
	//Variable declaration
	VkResult vkResult = VK_SUCCESS;

	uint32_t deviceExtensionCount = 0;

	vkResult = vkEnumerateDeviceExtensionProperties(vkPhysicalDevice_selected,NULL,&deviceExtensionCount,NULL);
	
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "fillDeviceExtensionNames():-First call to vkEnumerateDeviceExtensionProperties() is failed\n");
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "fillDeviceExtensionNames():- Device Extension Count = %u\n",deviceExtensionCount);
		fprintf(gpFile, "fillDeviceExtensionNames():-First call to vkEnumerateDeviceExtensionProperties() succeeded\n");
	}

	VkExtensionProperties* vkExtensionProperties_array = NULL;

	vkExtensionProperties_array = (VkExtensionProperties *) malloc(sizeof(VkExtensionProperties)*deviceExtensionCount);
	//error checking for malloc..

	vkResult = vkEnumerateDeviceExtensionProperties(vkPhysicalDevice_selected,NULL,&deviceExtensionCount,vkExtensionProperties_array);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "fillDeviceExtensionNames():-Second call to vkEnumerateDeviceExtensionProperties() is failed\n");
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "fillDeviceExtensionNames():-Second call to vkEnumerateDeviceExtensionProperties() succeeded\n");
	}

	char **deviceExtensionNames_array = NULL;

	deviceExtensionNames_array = (char **)malloc(sizeof(char *)*deviceExtensionCount);
	//error checking for malloc // assert macro can be used later (cpp)

	for (uint32_t i = 0; i < deviceExtensionCount; i++)
	{
		deviceExtensionNames_array[i] = (char *) malloc(sizeof(char)*strlen(vkExtensionProperties_array[i].extensionName)+1);
		memcpy(deviceExtensionNames_array[i],vkExtensionProperties_array[i].extensionName,strlen(vkExtensionProperties_array[i].extensionName)+1);
		fprintf(gpFile, "fillDeviceExtensionNames():- Vulkan Device Extension Name = %s\n",deviceExtensionNames_array[i]);
	}


	free(vkExtensionProperties_array);
	//free error checking..
	vkExtensionProperties_array = NULL;

	
	VkBool32 vulkanSwapchainExtensionFound = VK_FALSE;

	for (uint32_t i = 0 ; i < deviceExtensionCount; i++)
	{
		if(0 == strcmp(deviceExtensionNames_array[i],VK_KHR_SWAPCHAIN_EXTENSION_NAME))
		{
			vulkanSwapchainExtensionFound = VK_TRUE;
			enabledDeviceExtensionNames_array[enabledDeviceExtensionCount++] = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
		}

	}

	for (uint32_t i = 0 ; i < deviceExtensionCount; i++)
	{
			free(deviceExtensionNames_array[i]);
			//error checking needed
	}

	free(deviceExtensionNames_array);
	//error checking needed
	deviceExtensionNames_array = NULL;

	if(VK_FALSE == vulkanSwapchainExtensionFound)
	{
		vkResult = VK_ERROR_INITIALIZATION_FAILED; // return hardcoded failure.
		fprintf(gpFile, "fillDeviceExtensionNames():-vulkanSwapchainExtensionFound not found.\n");
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "fillDeviceExtensionNames():-vulkanSwapchainExtensionFound found.\n");
	}

	// Step 8 : Print only supported(enabled) device extension names.
	for(uint32_t i = 0; i < enabledDeviceExtensionCount ; i++)
	{
		fprintf(gpFile, "fillDeviceExtensionNames():-Enabled Vulkan Device Extension Name = %s\n",enabledDeviceExtensionNames_array[i]);
	}

	return vkResult;
}


VkResult createVulkanDevice(void)
{
	//function declaration
	VkResult fillDeviceExtensionNames(void);

	//variable declarations
	VkResult vkResult = VK_SUCCESS;

	//Code
	vkResult = fillDeviceExtensionNames();
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createVulkanDevice():-fillDeviceExtensionNames() is failed\n");
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createVulkanDevice():-fillDeviceExtensionNames() succeeded\n");
	}


	//newly added code
	float queuePriorities[1] = {1.0f};
	VkDeviceQueueCreateInfo vkDeviceQueueCreateInfo;
	memset((void *)&vkDeviceQueueCreateInfo,0,sizeof(VkDeviceQueueCreateInfo));
	vkDeviceQueueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
	vkDeviceQueueCreateInfo.pNext = NULL;
	vkDeviceQueueCreateInfo.flags = 0;
	vkDeviceQueueCreateInfo.queueFamilyIndex = graphicsQueueFamilyNotation_selected;
	vkDeviceQueueCreateInfo.queueCount = 1;
	vkDeviceQueueCreateInfo.pQueuePriorities = queuePriorities;


	//Initialize VkDeviceCreateInfo structure
	VkDeviceCreateInfo vkDeviceCreateInfo;
	memset((void *)&vkDeviceCreateInfo,0,sizeof(VkDeviceCreateInfo));

	vkDeviceCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
	vkDeviceCreateInfo.pNext = NULL;
	vkDeviceCreateInfo.flags = 0;
	vkDeviceCreateInfo.enabledExtensionCount = enabledDeviceExtensionCount;
	vkDeviceCreateInfo.ppEnabledExtensionNames = enabledDeviceExtensionNames_array;
	vkDeviceCreateInfo.enabledLayerCount = 0;
	vkDeviceCreateInfo.ppEnabledLayerNames = NULL;
	vkDeviceCreateInfo.pEnabledFeatures = NULL;
	
	//newly added code
	vkDeviceCreateInfo.queueCreateInfoCount = 1;
	vkDeviceCreateInfo.pQueueCreateInfos = &vkDeviceQueueCreateInfo;

	vkResult = vkCreateDevice(vkPhysicalDevice_selected,&vkDeviceCreateInfo,NULL,&vkDevice);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createVulkanDevice():-vkCreateDevice() is failed\n");
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createVulkanDevice():-vkCreateDevice() succeeded\n");
	}

	return vkResult;
}


void getDeviceQueue(void)
{
	//Code
	vkGetDeviceQueue(vkDevice,graphicsQueueFamilyNotation_selected,0,&vkQueue);

	if(VK_NULL_HANDLE==vkQueue)
	{
		fprintf(gpFile, "getDeviceQueue():-vkGetDeviceQueue() failed as it returned NULL for vkQueue\n");
	}
	else
	{
		fprintf(gpFile, "getDeviceQueue():-vkGetDeviceQueue() succeeded\n");
	}
	
	return;

}

VkResult getPhysicalDeviceSurfaceFormatAndColorSpace(void)
{
	VkResult vkResult = VK_SUCCESS;
	uint32_t formatCount = 0;

	//Code
	//Get the count of supported surface Color Formats 
	vkResult = vkGetPhysicalDeviceSurfaceFormatsKHR(vkPhysicalDevice_selected,vkSurfaceKHR,&formatCount,NULL);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "getPhysicalDeviceSurfaceFormatAndColorSpace():-First call to vkGetPhysicalDeviceSurfaceSupportKHR() is failed\n");
		return vkResult;
	}
	else if(0 == formatCount)
	{
		fprintf(gpFile, "getPhysicalDeviceSurfaceFormatAndColorSpace():- First call, resulted in physical devices surface formats khr count to 0 (%d)\n",vkResult);
		vkResult = VK_ERROR_INITIALIZATION_FAILED;
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "getPhysicalDeviceSurfaceFormatAndColorSpace():-First call to vkGetPhysicalDeviceSurfaceSupportKHR() succeeded\n");
	}

	// Step 2:-declare and allocate VkSurfaceFormatKHRArray
	VkSurfaceFormatKHR* vkSurfaceFormatKHR_array = (VkSurfaceFormatKHR *) malloc (formatCount* sizeof(VkSurfaceFormatKHR));
	//error checking for malloc..

	//filling the array
	vkResult = vkGetPhysicalDeviceSurfaceFormatsKHR(vkPhysicalDevice_selected,vkSurfaceKHR,&formatCount,vkSurfaceFormatKHR_array);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "getPhysicalDeviceSurfaceFormatAndColorSpace():-Second call to vkGetPhysicalDeviceSurfaceSupportKHR() is failed\n");
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "getPhysicalDeviceSurfaceFormatAndColorSpace():-Second call to vkGetPhysicalDeviceSurfaceSupportKHR() succeeded\n");
	}

	//Decide the surface color format first
	if( 1 == formatCount && VK_FORMAT_UNDEFINED == vkSurfaceFormatKHR_array[0].format)
	{
		vkFormat_color = VK_FORMAT_B8G8R8A8_UNORM;//all UNORM are floats
		fprintf(gpFile, "getPhysicalDeviceSurfaceFormatAndColorSpace():- vkFormat_color is VK_FORMAT_B8G8R8A8_UNORM\n");
	}
	else
	{
		vkFormat_color = vkSurfaceFormatKHR_array[0].format; 
		fprintf(gpFile, "getPhysicalDeviceSurfaceFormatAndColorSpace():- vkFormat_color is from vkSurfaceFormatKHR_array\n");
	}

	//Decide the color space
	vkColorSpaceKHR = vkSurfaceFormatKHR_array[0].colorSpace;

	if(vkSurfaceFormatKHR_array)
	{	
		free(vkSurfaceFormatKHR_array);
		vkSurfaceFormatKHR_array = NULL;
		fprintf(gpFile, "getPhysicalDevicePresentMode():-vkSurfaceFormatKHR_array free succeeded\n");
	}

	return vkResult;
}

VkResult getPhysicalDevicePresentMode(void)
{
	//variable declarations
	VkResult vkResult = VK_SUCCESS;
	uint32_t presentModeCount = 0;

	//code
	vkResult  = vkGetPhysicalDeviceSurfacePresentModesKHR(vkPhysicalDevice_selected,vkSurfaceKHR,&presentModeCount,NULL);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "getPhysicalDevicePresentMode():-First call to vkGetPhysicalDeviceSurfacePresentModeKHR() is failed\n");
		return vkResult;
	}
	else if(0 == presentModeCount)
	{
		fprintf(gpFile, "getPhysicalDevicePresentMode():- First call, resulted in physical devices surface Present Mode count to 0 (%d)\n",vkResult);
		vkResult = VK_ERROR_INITIALIZATION_FAILED;
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "getPhysicalDevicePresentMode():-First call to vkGetPhysicalDeviceSurfacePresentModeKHR() succeeded\n");
	}

	//filling the array
	VkPresentModeKHR* vkPresentModeKHR_enum = (VkPresentModeKHR *) malloc (presentModeCount* sizeof(VkPresentModeKHR));
	//error checking for malloc..

	vkResult = vkGetPhysicalDeviceSurfacePresentModesKHR(vkPhysicalDevice_selected,vkSurfaceKHR,&presentModeCount,vkPresentModeKHR_enum);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "getPhysicalDevicePresentMode():-Second call to vkGetPhysicalDeviceSurfacePresentModeKHR() is failed\n");
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "getPhysicalDevicePresentMode():-Second call to vkGetPhysicalDeviceSurfacePresentModeKHR() succeeded\n");
	}

	//Decide the presentation mode.
	for(uint32_t i = 0 ;  i < presentModeCount ; i++)
	{
		if( VK_PRESENT_MODE_MAILBOX_KHR == vkPresentModeKHR_enum[i])
		{
			vkPresentModeKHR = VK_PRESENT_MODE_MAILBOX_KHR;
			break;
		}
	}

	if ( VK_PRESENT_MODE_MAILBOX_KHR != vkPresentModeKHR)
	{
		vkPresentModeKHR = VK_PRESENT_MODE_FIFO_KHR;
	}

	fprintf(gpFile, "getPhysicalDevicePresentMode():-Value of vkPresentModeKHR is %d\n",vkPresentModeKHR);
	
	if(vkPresentModeKHR_enum)
	{
		free (vkPresentModeKHR_enum);
		vkPresentModeKHR_enum = NULL;
		fprintf(gpFile, "getPhysicalDevicePresentMode():-vkPresentModeKHR_enum free succeeded\n");
	}

	return vkResult;
}

//Swapchain
VkResult createSwapchain(VkBool32 vsync) 
{
//vsync -> we tell via this parameter, that while showing presentation mode, wheteher to map it with that .
	//If latency ok give false, if not give true.

	//Function declaration.
	VkResult getPhysicalDeviceSurfaceFormatAndColorSpace(void);
	VkResult getPhysicalDevicePresentMode(void);

	//variable declartion
	VkResult vkResult = VK_SUCCESS;


	//code
	//Color Format and Color Space. (STEP 1 of SWAPCHAIN)
	vkResult = getPhysicalDeviceSurfaceFormatAndColorSpace();
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createSwapchain():-getPhysicalDeviceSurfaceFormatAndColorSpace() is failed (%d)\n",vkResult);
	 	return vkResult;
	}
	else
	{
		fprintf(gpFile, "createSwapchain():-getPhysicalDeviceSurfaceFormatAndColorSpace() succeeded\n");
	}

	//STEP 2: GetPhysicalDeviceSurfaceCapabilities
	VkSurfaceCapabilitiesKHR vkSurfaceCapabilitiesKHR;
	memset((void *)&vkSurfaceCapabilitiesKHR,0,sizeof(VkSurfaceCapabilitiesKHR));

	vkResult = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(vkPhysicalDevice_selected,vkSurfaceKHR,&vkSurfaceCapabilitiesKHR);
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createSwapchain():-vkGetPhysicalDeviceSurfaceCapabilitiesKHR() is failed (%d)\n",vkResult);
	 	return vkResult;
	}
	else
	{
		fprintf(gpFile, "createSwapchain():-vkGetPhysicalDeviceSurfaceCapabilitiesKHR() succeeded\n");
	}

	//STEP 3:- Find out desired number of swapchain images.
	uint32_t testingNumberOfSwapchainImages = vkSurfaceCapabilitiesKHR.minImageCount + 1;
	uint32_t desiredNumberOfSwapchainImages = 0;

	if( ( 0 < vkSurfaceCapabilitiesKHR.maxImageCount ) && ( testingNumberOfSwapchainImages > vkSurfaceCapabilitiesKHR.maxImageCount))
	{
		desiredNumberOfSwapchainImages = vkSurfaceCapabilitiesKHR.maxImageCount;
	}
	else
	{
		desiredNumberOfSwapchainImages = vkSurfaceCapabilitiesKHR.minImageCount;
	}

	//STEP 4:- choose size of the swap chain image
	memset((void *)&vkExtent2D_swapchain,0,sizeof(VkExtent2D));

	if( UINT32_MAX != vkSurfaceCapabilitiesKHR.currentExtent.width)
	{
		vkExtent2D_swapchain.width = vkSurfaceCapabilitiesKHR.currentExtent.width;
		vkExtent2D_swapchain.height = vkSurfaceCapabilitiesKHR.currentExtent.height;
		fprintf(gpFile,"createSwapchain():- in If Swapchain width X height %d X %d \n",vkExtent2D_swapchain.width,vkExtent2D_swapchain.height);
	}
	else
	{
		//if surface size is already defined, then swapchain image size must match with it.
		VkExtent2D vkExtent2D;
		memset((void *)&vkExtent2D,0,sizeof(VkExtent2D));
		vkExtent2D.width = (uint32_t) winWidth;
		vkExtent2D.height = (uint32_t) winHeight;

		vkExtent2D_swapchain.width = glm::max(vkSurfaceCapabilitiesKHR.minImageExtent.width,glm::min(vkSurfaceCapabilitiesKHR.maxImageExtent.width,vkExtent2D.width));
		vkExtent2D_swapchain.height = glm::max(vkSurfaceCapabilitiesKHR.minImageExtent.height,glm::min(vkSurfaceCapabilitiesKHR.maxImageExtent.height,vkExtent2D.height));
		fprintf(gpFile,"createSwapchain():- in else Swapchain width X height %d X %d \n",vkExtent2D_swapchain.width,vkExtent2D_swapchain.height);
	}

	//STEP 5:- Set Swapchain image usage flag
	VkImageUsageFlags vkImageUsageFlags = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;//VK_IMAGE_USAGE_TRANSFER_SRC_BIT used for Texture,FBO,Compute.

	//STEP 6: Whether to consider pretransform/flipping or not.
	VkSurfaceTransformFlagBitsKHR vkSurfaceTransformFlagBitsKHR ;
	if(VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR & vkSurfaceCapabilitiesKHR.supportedTransforms)
	{
		vkSurfaceTransformFlagBitsKHR = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
	}
	else
	{
		vkSurfaceTransformFlagBitsKHR = vkSurfaceCapabilitiesKHR.currentTransform;
	}

	//STEP 7: Get Presentation Mode

	//Presentation mode
	vkResult = getPhysicalDevicePresentMode();
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createSwapchain():-getPhysicalDevicePresentMode() is failed (%d)\n",vkResult);
	 	return vkResult;
	}
	else
	{
		fprintf(gpFile, "createSwapchain():-getPhysicalDevicePresentMode() succeeded\n");
	}

	//STEP 8: initialize VkSwapchainCreateInfo Structure 
	VkSwapchainCreateInfoKHR vkSwapchainCreateInfoKHR;
	memset((void *)&vkSwapchainCreateInfoKHR,0,sizeof(VkSwapchainCreateInfoKHR));
	vkSwapchainCreateInfoKHR.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
	vkSwapchainCreateInfoKHR.pNext = NULL;
	vkSwapchainCreateInfoKHR.flags = 0;
	vkSwapchainCreateInfoKHR.surface = vkSurfaceKHR;
	vkSwapchainCreateInfoKHR.minImageCount = desiredNumberOfSwapchainImages;
	vkSwapchainCreateInfoKHR.imageFormat = vkFormat_color;
	vkSwapchainCreateInfoKHR.imageColorSpace = vkColorSpaceKHR;
	vkSwapchainCreateInfoKHR.imageExtent.width = vkExtent2D_swapchain.width;
	vkSwapchainCreateInfoKHR.imageExtent.height = vkExtent2D_swapchain.height;
	vkSwapchainCreateInfoKHR.imageUsage = vkImageUsageFlags;
	vkSwapchainCreateInfoKHR.preTransform = vkSurfaceTransformFlagBitsKHR;
	vkSwapchainCreateInfoKHR.imageArrayLayers = 1;
	vkSwapchainCreateInfoKHR.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE ;
	vkSwapchainCreateInfoKHR.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;//glColor3f() shevatcha 1, blending madhla 1
	vkSwapchainCreateInfoKHR.presentMode = vkPresentModeKHR;
	vkSwapchainCreateInfoKHR.clipped = VK_TRUE;
	//oldswapchain member will be used when we have resize

	//STEP 9:
	vkResult = vkCreateSwapchainKHR(vkDevice,&vkSwapchainCreateInfoKHR,NULL,&vkSwapchainKHR);
	if(VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createSwapchain():-vkCreateSwapchainKHR() is failed (%d)\n",vkResult);
	 	return vkResult;
	}
	else
	{
		fprintf(gpFile, "createSwapchain():-vkCreateSwapchainKHR() succeeded\n");
	}


	return vkResult;
}



VkResult createImagesAndImageViews(void)
{

	//variable declartion
	VkResult vkResult = VK_SUCCESS;
	
	//function prototype
	VkResult getSupportedDepthFormats(void);

	//Step1:- Get Swapchaing image count.
	vkResult = vkGetSwapchainImagesKHR(vkDevice,vkSwapchainKHR,&swapChainImageCount,NULL);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createImagesAndImageViews():-First call to vkGetSwapchainImagesKHR() is failed (%d)\n",vkResult);
		return vkResult;
	}
	else if(0 == swapChainImageCount)
	{
		fprintf(gpFile, "createImagesAndImageViews():- First call to vkGetSwapchainImagesKHR() resulted in swapchain count to 0 (%d)\n",vkResult);
		vkResult = VK_ERROR_INITIALIZATION_FAILED;
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createImagesAndImageViews():-First call to vkGetSwapchainImagesKHR() succeeded and gave swapchain image count (%d)\n",swapChainImageCount);
	}

	//Step2:- Allocate the swapchain image array.
	swapChainImage_array = (VkImage*)malloc(sizeof(VkImage)* swapChainImageCount);
	//do error checking for malloc.

	//Step3:- Fill the array by swapchain images.
	vkResult = vkGetSwapchainImagesKHR(vkDevice,vkSwapchainKHR,&swapChainImageCount,swapChainImage_array);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createImagesAndImageViews():-Second call to vkGetSwapchainImagesKHR() is failed (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createImagesAndImageViews():-Second call to vkGetSwapchainImagesKHR() succeeded and gave swapchain images in array (%d)\n",vkResult);
	}

	//Step4:- Allocate array of swapchain image view
	swapChainImageViews_array = (VkImageView*)malloc(sizeof(VkImageView)* swapChainImageCount);
	//do error checking for malloc.

	//Step5:- Initialize VkImageViewCreateInfo structure
	VkImageViewCreateInfo vkImageViewCreateInfo;

	memset((void *)&vkImageViewCreateInfo,0,sizeof(VkImageViewCreateInfo));

	vkImageViewCreateInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
	vkImageViewCreateInfo.pNext = NULL;
	vkImageViewCreateInfo.flags = 0;
	vkImageViewCreateInfo.format = vkFormat_color;
 	vkImageViewCreateInfo.components.r = VK_COMPONENT_SWIZZLE_R; //components is of VkComponentMapping structure type //LIGHTS LA in RTR 
  	vkImageViewCreateInfo.components.g = VK_COMPONENT_SWIZZLE_G;
  	vkImageViewCreateInfo.components.b = VK_COMPONENT_SWIZZLE_B;
  	vkImageViewCreateInfo.components.a = VK_COMPONENT_SWIZZLE_A;
	//VkComponentSwizzle enum https://registry.khronos.org/vulkan/specs/latest/man/html/VkComponentSwizzle.html

  	vkImageViewCreateInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; // (DirectX 12 madhe aayushyacha anta kadhi yeil as vichar karaila lavto/in ray tracing sanyas gheila lavto)
  	//subresourceRange is member of VkImageSubresourceRange https://registry.khronos.org/vulkan/specs/latest/man/html/VkImageSubresourceRange.html
  	//aspectMask is enum 
  	//aspectMask:--whch part of Image or whole of the Image is going to be affected by image barrier.

  	vkImageViewCreateInfo.subresourceRange.baseMipLevel = 0;
  	vkImageViewCreateInfo.subresourceRange.levelCount = 1;
  	vkImageViewCreateInfo.subresourceRange.baseArrayLayer = 0;
  	vkImageViewCreateInfo.subresourceRange.layerCount = 1;
  	vkImageViewCreateInfo.viewType = VK_IMAGE_VIEW_TYPE_2D; //VkImageViewType enum (https://registry.khronos.org/vulkan/specs/latest/man/html/VkImageViewType.html)

  	//Step6:Now fill image view array by using above struct.
  	for (uint32_t i = 0; i < swapChainImageCount ; i++)
  	{
  		vkImageViewCreateInfo.image = swapChainImage_array[i];
  		vkResult = vkCreateImageView(vkDevice,&vkImageViewCreateInfo,NULL,&swapChainImageViews_array[i]);
  		if (VK_SUCCESS != vkResult)
		{
			fprintf(gpFile, "createImagesAndImageViews():- VkCreateImageView() is failed for iteration  %d .  (%d)\n",i,vkResult);
			return vkResult;
		}
		else
		{
			fprintf(gpFile, "createImagesAndImageViews():- VkCreateImageView() succeeded for iteration %d .\n",i);
		}
  	}

	
  	//For Depth Image
  	vkResult = getSupportedDepthFormats();
  	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createImagesAndImageViews():-Call to getSupportedDepthFormats() is failed (%d)\n",vkResult);
		fflush(gpFile);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createImagesAndImageViews():-Call to getSupportedDepthFormats() succeeded (%d)\n",vkResult);
		fflush(gpFile);
	}

	fprintf(gpFile, "createImagesAndImageViews():-Call before setting  VkImageCreateInfo() \n");
	fflush(gpFile);

    //For depth image initialize VkImageCreateInfo
	VkImageCreateInfo vkImageCreateInfo;
	
	memset((void *)&vkImageCreateInfo,0,sizeof(VkImageCreateInfo));

	fprintf(gpFile, "createImagesAndImageViews():-Call after memset of  VkImageCreateInfo() \n");
	fflush(gpFile);

	vkImageCreateInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
	vkImageCreateInfo.pNext = NULL;
	vkImageCreateInfo.flags = 0;
	vkImageCreateInfo.imageType = VK_IMAGE_TYPE_2D;
	vkImageCreateInfo.format = vkFormat_depth;
	vkImageCreateInfo.extent.width = winWidth;
	vkImageCreateInfo.extent.height = winHeight;
	vkImageCreateInfo.extent.depth = 1;
	vkImageCreateInfo.mipLevels = 1;
	vkImageCreateInfo.arrayLayers = 1;
	vkImageCreateInfo.samples = VK_SAMPLE_COUNT_1_BIT;
	vkImageCreateInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
	vkImageCreateInfo.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;

	fprintf(gpFile, "createImagesAndImageViews():-Call before to vkCreateImage() \n");
	fflush(gpFile);

	vkResult = vkCreateImage(vkDevice,&vkImageCreateInfo,NULL,&vkImage_depth);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createImagesAndImageViews():-Call to vkCreateImage() is failed (%d)\n",vkResult);
		fflush(gpFile);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createImagesAndImageViews():-Call to vkCreateImage() succeeded (%d)\n",vkResult);
		fflush(gpFile);
	}

	//memory requirements for depth image
	VkMemoryRequirements vkMemoryRequirements;

	memset((void *)&vkMemoryRequirements,0,sizeof(VkMemoryRequirements));

	vkGetImageMemoryRequirements(vkDevice,vkImage_depth,&vkMemoryRequirements);//no error checking.

	VkMemoryAllocateInfo vkMemoryAllocateInfo;

	memset((void *)&vkMemoryAllocateInfo,0,sizeof(VkMemoryAllocateInfo));

	vkMemoryAllocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	vkMemoryAllocateInfo.pNext = NULL;
	vkMemoryAllocateInfo.allocationSize = vkMemoryRequirements.size;
	vkMemoryAllocateInfo.memoryTypeIndex = 0; //initial value before entering into loop

	for(uint32_t i = 0 ; i < vkPhysicalDeviceMemoryProperties.memoryTypeCount ; i++)
	{
		if(1==(vkMemoryRequirements.memoryTypeBits & 1))
		{
			if(vkPhysicalDeviceMemoryProperties.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT )
			{
				vkMemoryAllocateInfo.memoryTypeIndex = i;
				break;
			}
		}
		vkMemoryRequirements.memoryTypeBits >>= 1;
	}

	vkResult = vkAllocateMemory(vkDevice,&vkMemoryAllocateInfo,NULL,&vkDeviceMemory_depth);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createImagesAndImageViews():-Call to vkAllocateMemory() is failed (%d)\n",vkResult);
		fflush(gpFile);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createImagesAndImageViews():-Call to vkAllocateMemory() succeeded \n");
		fflush(gpFile);
	}

//vkBindImageMemory()--> It binds vulkan device memory handle wih the vulkan buffer object handle
	vkResult = vkBindImageMemory(vkDevice,vkImage_depth,vkDeviceMemory_depth,0);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createImagesAndImageViews():-Call to vkBindImageMemory() is failed (%d)\n",vkResult);
		fflush(gpFile);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createImagesAndImageViews():-Call to vkBindImageMemory() succeeded \n");
		fflush(gpFile);
	}

	//create Image view for above depth image
	memset((void *)&vkImageViewCreateInfo,0,sizeof(VkImageViewCreateInfo));

	vkImageViewCreateInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
	vkImageViewCreateInfo.pNext = NULL;
	vkImageViewCreateInfo.flags = 0;
	vkImageViewCreateInfo.format = vkFormat_depth;
	//VkComponentSwizzle enum https://registry.khronos.org/vulkan/specs/latest/man/html/VkComponentSwizzle.html

  	vkImageViewCreateInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT; // (DirectX 12 madhe aayushyacha anta kadhi yeil as vichar karaila lavto/in ray tracing sanyas gheila lavto)
  	//subresourceRange is member of VkImageSubresourceRange https://registry.khronos.org/vulkan/specs/latest/man/html/VkImageSubresourceRange.html
  	//aspectMask is enum 
  	//aspectMask:--whch part of Image or whole of the Image is going to be affected by image barrier.
  	vkImageViewCreateInfo.subresourceRange.baseMipLevel = 0;
  	vkImageViewCreateInfo.subresourceRange.levelCount = 1;
  	vkImageViewCreateInfo.subresourceRange.baseArrayLayer = 0;
  	vkImageViewCreateInfo.subresourceRange.layerCount = 1;
  	vkImageViewCreateInfo.viewType = VK_IMAGE_VIEW_TYPE_2D; //VkImageViewType enum (https://registry.khronos.org/vulkan/specs/latest/man/html/VkImageViewType.html)
	vkImageViewCreateInfo.image = vkImage_depth;

  	//Step6:Now fill image view array by using above struct.
  	vkResult = vkCreateImageView(vkDevice,&vkImageViewCreateInfo,NULL,&vkImageView_depth);
  	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createImagesAndImageViews():- vkCreateImageView() for depth is failed %d\n",vkResult);
		fflush(gpFile);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createImagesAndImageViews():- VkCreateImageView() for depth succeeded.\n");
		fflush(gpFile);
	}

	return vkResult;
	//further 4 steps in uninitalize()
}


VkResult getSupportedDepthFormats(void)
{
	VkResult vkResult = VK_SUCCESS;

	//code
	VkFormat vkFormat_depth_array[]=
	{
		VK_FORMAT_D32_SFLOAT_S8_UINT,
		VK_FORMAT_D32_SFLOAT,
		VK_FORMAT_D24_UNORM_S8_UINT,
		VK_FORMAT_D16_UNORM_S8_UINT,
		VK_FORMAT_D16_UNORM
	};

	for(uint32_t i=0; i<(sizeof(vkFormat_depth_array)/sizeof(vkFormat_depth_array[0])); i++)
	{
		VkFormatProperties vkFormatProperties;
		memset((void *)&vkFormatProperties,0,sizeof(VkFormatProperties));

		fprintf(gpFile, "getSupportedDepthFormats():- after memset of VkFormatProperties.\n");
		fflush(gpFile);
		vkGetPhysicalDeviceFormatProperties(vkPhysicalDevice_selected,vkFormat_depth_array[i],&vkFormatProperties);
		fprintf(gpFile, "getSupportedDepthFormats():- after vkGetPhysicalDeviceFormatProperties call.\n");
		fflush(gpFile);
		if(vkFormatProperties.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT )
		{
			fprintf(gpFile, "getSupportedDepthFormats():- inside the if. %d\n",vkFormat_depth_array[i]);
			fflush(gpFile);
			vkFormat_depth = vkFormat_depth_array[i];
			vkResult = VK_SUCCESS;
			break;
		}
	}

	
	return vkResult;
}

VkResult createCommandPool(void)
{
	VkResult vkResult = VK_SUCCESS;

	//Step1: 
	VkCommandPoolCreateInfo vkCommandPoolCreateInfo;

	memset((void *)&vkCommandPoolCreateInfo,0,sizeof(VkCommandPoolCreateInfo));

	vkCommandPoolCreateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
	vkCommandPoolCreateInfo.pNext = NULL;
	vkCommandPoolCreateInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;//2nch flags, transfer bit and the reset one.
	//reset one are long live, transfer one are not long live.
	vkCommandPoolCreateInfo.queueFamilyIndex = graphicsQueueFamilyNotation_selected;

	vkResult = vkCreateCommandPool(vkDevice,&vkCommandPoolCreateInfo,NULL,&vkCommandPool);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createCommandPool():-Call to vkCreateCommandPool() is failed (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createCommandPool():-Call to vkCreateCommandPool() succeeded \n");
	}


	return vkResult;
}

VkResult createCommandBuffers(void)
{
	VkResult vkResult = VK_SUCCESS;


	//code
	//VkCommandBufferAllocateInfo initialization.
	VkCommandBufferAllocateInfo vkCommandBufferAllocateInfo;

	memset((void *)&vkCommandBufferAllocateInfo,0,sizeof(VkCommandBufferAllocateInfo));

	vkCommandBufferAllocateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
	vkCommandBufferAllocateInfo.pNext = NULL;
	//vkCommandBufferAllocateInfo.flags = 0;
	vkCommandBufferAllocateInfo.commandPool = vkCommandPool;
	vkCommandBufferAllocateInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
	//primary and secondary there are only 2 types
	// primary buffer can be submitted and secondary buffer can be never get submitted, but they are called within the primary command buffers.
	vkCommandBufferAllocateInfo.commandBufferCount = 1;

	vkCommandBuffer_array = (VkCommandBuffer*)malloc (sizeof(VkCommandBuffer)*swapChainImageCount);
	//error checking for malloc.

	//Step3 :-  Allocate Commandbuffer.
	for(uint32_t i = 0 ; i < swapChainImageCount ; i++)
	{
		vkResult = vkAllocateCommandBuffers(vkDevice,&vkCommandBufferAllocateInfo,&vkCommandBuffer_array[i]);
		if (VK_SUCCESS != vkResult)
		{
			fprintf(gpFile, "createCommandBuffers():- vkAllocateCommandBuffers() is failed for iteration  %d .  (%d)\n",i,vkResult);
			return vkResult;
		}
		else
		{
			fprintf(gpFile, "createCommandBuffers():- vkAllocateCommandBuffers() succeeded for iteration %d .\n",i);
		}
	}


	return vkResult;
}

//--

VkResult createVertexBuffer(void)
{
	VkResult vkResult = VK_SUCCESS;
	BOOL bRes = FALSE;

	bool loadObjFile(const char *, std::vector<glm::vec3> &, std::vector<glm::vec2> &, std::vector<glm::vec3> &);
	bool loadGLTFFile(const char *, std::vector<glm::vec3>&, std::vector<glm::vec2> &, std::vector<glm::vec3> &);
	//bool loadGLTFFile(const char *, std::vector<glm::vec3>&, std::vector<glm::vec2> &, std::vector<glm::vec3> &, std::vector<glm::vec4> &);


	//bRes = loadObjFile("./southmandir.obj",vertices_mandir,uvs_mandir,normals_mandir);
	//bRes = loadGLTFFile("./2CylinderEngine.gltf",vertices_mandir,uvs_mandir,normals_mandir,colors_mandir);
	bRes = loadGLTFFile("./old_rusty_car.glb",vertices_mandir,uvs_mandir,normals_mandir);
	//bRes = loadGLTFFile("./car_transform.glb",vertices_mandir,uvs_mandir,normals_mandir);
	if(bRes)
	{
		fprintf(gpFile, "2CylinderEngine gltf Loaded :-- Success!!!!!!\n");
		bRes =  false;
	}
	else
	{
		fprintf(gpFile, "2CylinderEngine gltf Loaded :-- Failure!!!!!\n");
	}

	fprintf(gpFile, "Loaded GLB: vertices=%zu, texcoords=%zu, normals=%zu\n",
        vertices_mandir.size(), uvs_mandir.size(), normals_mandir.size());

	//for position
	memset((void *)&vertexData_position,0,sizeof(VertexData));

	VkBufferCreateInfo vkBufferCreateInfo;

	memset((void *)&vkBufferCreateInfo,0,sizeof(VkBufferCreateInfo));

	vkBufferCreateInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	vkBufferCreateInfo.pNext = NULL;
	vkBufferCreateInfo.flags = 0;//Valid flags are used in scatter buffer.(used in sparse buffers)
	// vkBufferCreateInfo.size = sizeof(vertices_mandir);
	vkBufferCreateInfo.size = sizeof(glm::vec3) * vertices_mandir.size();
	vkBufferCreateInfo.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
	//sharingMode , queueFamilyCount ,  pQueueFamilyIndex --> used when ekch buffer shared use karaicha in multiple queue.
	//as we memset, so it is 0, so exclusive, exclusive means single queue sathi, and not to concurrent.

// In Vulkan, Memory allocation is not done in bytes but it is done in regions, the max number of regions should be minimum 4096.
//vulkan demands/recommends using small number of large sized allocations and use them repetatively for different resources.

	vkResult = vkCreateBuffer(vkDevice,&vkBufferCreateInfo,NULL,&vertexData_position.vkBuffer);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createVertexBuffer():-Call to VkCreateBuffer() is failed  for position (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createVertexBuffer():-Call to VkCreateBuffer() succeeded for position \n");
	}

	VkMemoryRequirements vkMemoryRequirements;

	memset((void *)&vkMemoryRequirements,0,sizeof(VkMemoryRequirements));

	vkGetBufferMemoryRequirements(vkDevice,vertexData_position.vkBuffer,&vkMemoryRequirements);//no error checking.

	VkMemoryAllocateInfo vkMemoryAllocateInfo;

	memset((void *)&vkMemoryAllocateInfo,0,sizeof(VkMemoryAllocateInfo));

	vkMemoryAllocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	vkMemoryAllocateInfo.pNext = NULL;
	vkMemoryAllocateInfo.allocationSize = vkMemoryRequirements.size;
	vkMemoryAllocateInfo.memoryTypeIndex = 0; //initial value before entering into loop

	for(uint32_t i = 0 ; i < vkPhysicalDeviceMemoryProperties.memoryTypeCount ; i++)
	{
		if(1==(vkMemoryRequirements.memoryTypeBits & 1))
		{
			if(vkPhysicalDeviceMemoryProperties.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)
			{
				vkMemoryAllocateInfo.memoryTypeIndex = i;
				break;
			}
		}
		vkMemoryRequirements.memoryTypeBits >>= 1;
	}

	vkResult = vkAllocateMemory(vkDevice,&vkMemoryAllocateInfo,NULL,&vertexData_position.vkDeviceMemory);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createVertexBuffer():-Call to vkAllocateMemory() is failed for position (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createVertexBuffer():-Call to vkAllocateMemory() succeeded for position \n");
	}

//VkBindBufferMemory()--> It binds vulkan device memory handle wih the vulkan buffer object handle
	vkResult = vkBindBufferMemory(vkDevice,vertexData_position.vkBuffer,vertexData_position.vkDeviceMemory,0);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createVertexBuffer():-Call to vKBindBufferMemory() is failed for position (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createVertexBuffer():-Call to vKBindBufferMemory() succeeded for position \n");
	}

	void *data = NULL;
	vkResult = vkMapMemory(vkDevice,vertexData_position.vkDeviceMemory,0,vkMemoryAllocateInfo.allocationSize,0,&data);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createVertexBuffer():-Call to VkMapMemory() is failed for position (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createVertexBuffer():-Call to VkMapMemory() succeeded for position \n");
	}

	//Actually memory mapped I/O
	memcpy(data,vertices_mandir.data(),sizeof(glm::vec3) * vertices_mandir.size());


	//VkUnmap memory
	vkUnmapMemory(vkDevice,vertexData_position.vkDeviceMemory);

	
//for square_texcoords
	memset((void *)&vertexData_texcoord,0,sizeof(VertexData));

	memset((void *)&vkBufferCreateInfo,0,sizeof(VkBufferCreateInfo));

	vkBufferCreateInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	vkBufferCreateInfo.pNext = NULL;
	vkBufferCreateInfo.flags = 0;//Valid flags are used in scatter buffer.(used in sparse buffers)
	vkBufferCreateInfo.size = sizeof(glm::vec2) * uvs_mandir.size();
	vkBufferCreateInfo.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
	//sharingMode , queueFamilyCount ,  pQueueFamilyIndex --> used when ekch buffer shared use karaicha in multiple queue.
	//as we memset, so it is 0, so exclusive, exclusive means single queue sathi, and not to concurrent.

// In Vulkan, Memory allocation is not done in bytes but it is done in regions, the max number of regions should be minimum 4096.
//vulkan demands/recommends using small number of large sized allocations and use them repetatively for different resources.

	vkResult = vkCreateBuffer(vkDevice,&vkBufferCreateInfo,NULL,&vertexData_texcoord.vkBuffer);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createVertexBuffer():-Call to VkCreateBuffer() is failed for square_texcoords (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createVertexBuffer():-Call to VkCreateBuffer() succeeded for square_texcoords \n");
	}

	memset((void *)&vkMemoryRequirements,0,sizeof(VkMemoryRequirements));

	vkGetBufferMemoryRequirements(vkDevice,vertexData_texcoord.vkBuffer,&vkMemoryRequirements);//no error checking.

	memset((void *)&vkMemoryAllocateInfo,0,sizeof(VkMemoryAllocateInfo));

	vkMemoryAllocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	vkMemoryAllocateInfo.pNext = NULL;
	vkMemoryAllocateInfo.allocationSize = vkMemoryRequirements.size;
	vkMemoryAllocateInfo.memoryTypeIndex = 0; //initial value before entering into loop

	for(uint32_t i = 0 ; i < vkPhysicalDeviceMemoryProperties.memoryTypeCount ; i++)
	{
		if(1==(vkMemoryRequirements.memoryTypeBits & 1))
		{
			if(vkPhysicalDeviceMemoryProperties.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)
			{
				vkMemoryAllocateInfo.memoryTypeIndex = i;
				break;
			}
		}
		vkMemoryRequirements.memoryTypeBits >>= 1;
	}

	vkResult = vkAllocateMemory(vkDevice,&vkMemoryAllocateInfo,NULL,&vertexData_texcoord.vkDeviceMemory);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createVertexBuffer():-Call to vkAllocateMemory() is failed for square_texcoords (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createVertexBuffer():-Call to vkAllocateMemory() succeeded for square_texcoords \n");
	}

//VkBindBufferMemory()--> It binds vulkan device memory handle wih the vulkan buffer object handle
	vkResult = vkBindBufferMemory(vkDevice,vertexData_texcoord.vkBuffer,vertexData_texcoord.vkDeviceMemory,0);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createVertexBuffer():-Call to vKBindBufferMemory() is failed for square_texcoords (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createVertexBuffer():-Call to vKBindBufferMemory() succeeded for square_texcoords \n");
	}

	data = NULL;
	vkResult = vkMapMemory(vkDevice,vertexData_texcoord.vkDeviceMemory,0,vkMemoryAllocateInfo.allocationSize,0,&data);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createVertexBuffer():-Call to VkMapMemory() is failed for square_texcoords (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createVertexBuffer():-Call to VkMapMemory() succeeded for square_texcoords \n");
	}

	//Actually memory mapped I/O
	memcpy(data, uvs_mandir.data(),sizeof(glm::vec2) * uvs_mandir.size());


	//VkUnmap memory
	vkUnmapMemory(vkDevice,vertexData_texcoord.vkDeviceMemory);


	//for normals
	memset((void *)&vertexData_normal,0,sizeof(VertexData));

	memset((void *)&vkBufferCreateInfo,0,sizeof(VkBufferCreateInfo));

	vkBufferCreateInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	vkBufferCreateInfo.pNext = NULL;
	vkBufferCreateInfo.flags = 0;//Valid flags are used in scatter buffer.(used in sparse buffers)
	vkBufferCreateInfo.size = sizeof(glm::vec3) * normals_mandir.size();
	vkBufferCreateInfo.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
	//sharingMode , queueFamilyCount ,  pQueueFamilyIndex --> used when ekch buffer shared use karaicha in multiple queue.
	//as we memset, so it is 0, so exclusive, exclusive means single queue sathi, and not to concurrent.

// In Vulkan, Memory allocation is not done in bytes but it is done in regions, the max number of regions should be minimum 4096.
//vulkan demands/recommends using small number of large sized allocations and use them repetatively for different resources.

	vkResult = vkCreateBuffer(vkDevice,&vkBufferCreateInfo,NULL,&vertexData_normal.vkBuffer);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createVertexBuffer():-Call to VkCreateBuffer() is failed for normal (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createVertexBuffer():-Call to VkCreateBuffer() succeeded for normal \n");
	}

	memset((void *)&vkMemoryRequirements,0,sizeof(VkMemoryRequirements));

	vkGetBufferMemoryRequirements(vkDevice,vertexData_normal.vkBuffer,&vkMemoryRequirements);//no error checking.

	memset((void *)&vkMemoryAllocateInfo,0,sizeof(VkMemoryAllocateInfo));

	vkMemoryAllocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	vkMemoryAllocateInfo.pNext = NULL;
	vkMemoryAllocateInfo.allocationSize = vkMemoryRequirements.size;
	vkMemoryAllocateInfo.memoryTypeIndex = 0; //initial value before entering into loop

	for(uint32_t i = 0 ; i < vkPhysicalDeviceMemoryProperties.memoryTypeCount ; i++)
	{
		if(1==(vkMemoryRequirements.memoryTypeBits & 1))
		{
			if(vkPhysicalDeviceMemoryProperties.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)
			{
				vkMemoryAllocateInfo.memoryTypeIndex = i;
				break;
			}
		}
		vkMemoryRequirements.memoryTypeBits >>= 1;
	}

	vkResult = vkAllocateMemory(vkDevice,&vkMemoryAllocateInfo,NULL,&vertexData_normal.vkDeviceMemory);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createVertexBuffer():-Call to vkAllocateMemory() is failed for normal (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createVertexBuffer():-Call to vkAllocateMemory() succeeded for normal \n");
	}

//VkBindBufferMemory()--> It binds vulkan device memory handle wih the vulkan buffer object handle
	vkResult = vkBindBufferMemory(vkDevice,vertexData_normal.vkBuffer,vertexData_normal.vkDeviceMemory,0);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createVertexBuffer():-Call to vKBindBufferMemory() is failed for normal (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createVertexBuffer():-Call to vKBindBufferMemory() succeeded for normal \n");
	}

	data = NULL;

	vkResult = vkMapMemory(vkDevice,vertexData_normal.vkDeviceMemory,0,vkMemoryAllocateInfo.allocationSize,0,&data);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createVertexBuffer():-Call to VkMapMemory() is failed for normal (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createVertexBuffer():-Call to VkMapMemory() succeeded for normal \n");
	}

	//Actually memory mapped I/O
	memcpy(data,normals_mandir.data(),sizeof(glm::vec3) * normals_mandir.size());


	//VkUnmap memory
	vkUnmapMemory(vkDevice,vertexData_normal.vkDeviceMemory);

	return vkResult;
}

// VkResult createTexture(const char* textureFileName)
VkResult createTexture(void)
{
	//variable decalarations
	VkResult vkResult = VK_SUCCESS;
	uint8_t* image_data  = NULL;
	int texture_width, texture_height,texture_channels;

//	image_data = stbi_load_from_file(fp,&texture_width,&texture_height,&texture_channels,STBI_rgb_alpha);
	image_data = stbi_load_from_memory( glbModelTextureBytes,glbModelTextureSize, &texture_width,&texture_height,&texture_channels,STBI_rgb_alpha);
	if(NULL == image_data || texture_width <= 0 || texture_height <= 0 || texture_channels <= 0)
	{
		fprintf(gpFile,"createTexture():- stbi_load_from_memory() failed to get the image info \n");
		vkResult = VK_ERROR_INITIALIZATION_FAILED;
		return vkResult;
	}

	stbi_write_png("texture_from_glb_model.png",texture_width, texture_height,4,image_data,texture_width * 4);
	fprintf(gpFile, "createTexture():- Write texture to a file to identify if black or has correct colors\n");

	VkDeviceSize image_size = texture_width * texture_height * 4; //4 for RGBA //VkDeviceSize is uint64_t internally.

	//Step 2:-Put the above data in staging buffer
	VkBuffer vkBuffer_stagingBuffer = VK_NULL_HANDLE;
	VkDeviceMemory vkDeviceMemory_stagingBuffer = VK_NULL_HANDLE;
	VkBufferCreateInfo vkBufferCreateInfo_stagingBuffer;
	
	memset((void *)&vkBufferCreateInfo_stagingBuffer,0,sizeof(VkBufferCreateInfo));

	vkBufferCreateInfo_stagingBuffer.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	vkBufferCreateInfo_stagingBuffer.pNext = NULL;
	vkBufferCreateInfo_stagingBuffer.flags = 0;
	vkBufferCreateInfo_stagingBuffer.size = image_size;//VkDeviceSize is uint64_t internally.
	vkBufferCreateInfo_stagingBuffer.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT; //transfer
	vkBufferCreateInfo_stagingBuffer.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

	vkResult = vkCreateBuffer(vkDevice,&vkBufferCreateInfo_stagingBuffer,NULL,&vkBuffer_stagingBuffer);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createTexture():-Call to VkCreateBuffer() is failed for staging buffer (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createTexture():-Call to VkCreateBuffer() succeeded for staging buffer\n");
	}

	VkMemoryRequirements vkMemoryRequirements_stagingBuffer;
	memset((void *)&vkMemoryRequirements_stagingBuffer,0,sizeof(VkMemoryRequirements));

	vkGetBufferMemoryRequirements(vkDevice,vkBuffer_stagingBuffer,&vkMemoryRequirements_stagingBuffer);//no error checking.

	VkMemoryAllocateInfo vkMemoryAllocateInfo_stagingBuffer;

	memset((void *)&vkMemoryAllocateInfo_stagingBuffer,0,sizeof(VkMemoryAllocateInfo));

	vkMemoryAllocateInfo_stagingBuffer.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	vkMemoryAllocateInfo_stagingBuffer.pNext = NULL;
	vkMemoryAllocateInfo_stagingBuffer.allocationSize = vkMemoryRequirements_stagingBuffer.size;
	vkMemoryAllocateInfo_stagingBuffer.memoryTypeIndex = 0; //initial value before entering into loop
	
	for(uint32_t i = 0 ; i < vkPhysicalDeviceMemoryProperties.memoryTypeCount ; i++)
	{
		if(1==(vkMemoryRequirements_stagingBuffer.memoryTypeBits & 1))
		{
			if(vkPhysicalDeviceMemoryProperties.memoryTypes[i].propertyFlags & (VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT))
			{
				vkMemoryAllocateInfo_stagingBuffer.memoryTypeIndex = i;
				break;
			}
		}
		vkMemoryRequirements_stagingBuffer.memoryTypeBits >>= 1;
	}

	vkResult = vkAllocateMemory(vkDevice,&vkMemoryAllocateInfo_stagingBuffer,NULL,&vkDeviceMemory_stagingBuffer);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createTexture():-Call to vkAllocateMemory() is failed for staging buffer (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createTexture():-Call to vkAllocateMemory() succeeded for staging buffer \n");
	}

	vkResult = vkBindBufferMemory(vkDevice,vkBuffer_stagingBuffer,vkDeviceMemory_stagingBuffer,0);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createTexture():-Call to vKBindBufferMemory() is failed for staging buffer (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createTexture():-Call to vKBindBufferMemory() succeeded for staging buffer \n");
	}

	void *data = NULL;
	vkResult = vkMapMemory(vkDevice,vkDeviceMemory_stagingBuffer,0,image_size,0,&data);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createTexture():-Call to VkMapMemory() is failed for staging buffer (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createTexture():-Call to VkMapMemory() succeeded for staging buffer \n");
	}

	memcpy(data,image_data,image_size);

	vkUnmapMemory(vkDevice,vkDeviceMemory_stagingBuffer);

	//As copying of image data is done into the staging buffer, we can free the actual image data given by STB.
	stbi_image_free(image_data);
	image_data = NULL;
	fprintf(gpFile, "createTexture():-Freeing of image_data is done by stbi_image_free() \n");


	//Step 3:-
	//Create device only visible, empty but enough sized vkImage equal to the size of Image (Width of Image X Height of Image)
	VkImageCreateInfo vkImageCreateInfo;
	memset((void *)&vkImageCreateInfo,0,sizeof(VkImageCreateInfo));

	vkImageCreateInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
	vkImageCreateInfo.pNext = NULL;
	vkImageCreateInfo.flags = 0;
	vkImageCreateInfo.imageType = VK_IMAGE_TYPE_2D; //imp
	//vkImageCreateInfo.format = VK_FORMAT_B8G8R8A8_UNORM; validation ala 
	//VUID-VkImageViewCreateInfo-image-01762
	//If image was not created with the VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT flag, 
	// or if the format of the image is a multi-planar format and if subresourceRange.aspectMask is 
	// VK_IMAGE_ASPECT_COLOR_BIT, format must be identical to the format used to create image
	vkImageCreateInfo.format = VK_FORMAT_R8G8B8A8_SRGB;
	//VK_FORMAT_R8G8B8A8_UNORM;//in some sample can be found as SRGB, sir has done this to work on all platform android/iphone/mac so
	vkImageCreateInfo.extent.width = texture_width;
	vkImageCreateInfo.extent.height = texture_height;
	vkImageCreateInfo.extent.depth = 1;
	vkImageCreateInfo.mipLevels = 1;
	vkImageCreateInfo.arrayLayers = 1;
	vkImageCreateInfo.samples = VK_SAMPLE_COUNT_1_BIT;
	vkImageCreateInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
	vkImageCreateInfo.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT; //DST is for destination, we will be sampling so another bit
	vkImageCreateInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
	vkImageCreateInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;//too much important, ahead

	vkResult = vkCreateImage(vkDevice,&vkImageCreateInfo,NULL,&vkImage_texture);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createTexture():-Call to vkCreateImage() is failed for vkImage_texture (%d)\n",vkResult);
		fflush(gpFile);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createTexture():-Call to vkCreateImage() succeeded for vkImage_texture (%d)\n",vkResult);
		fflush(gpFile);
	}

	VkMemoryRequirements vkMemoryRequirements_image;

	memset((void *)&vkMemoryRequirements_image,0,sizeof(VkMemoryRequirements));

	vkGetImageMemoryRequirements(vkDevice,vkImage_texture,&vkMemoryRequirements_image);//no error checking.

	VkMemoryAllocateInfo vkMemoryAllocateInfo_image;

	memset((void *)&vkMemoryAllocateInfo_image,0,sizeof(VkMemoryAllocateInfo));

	vkMemoryAllocateInfo_image.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	vkMemoryAllocateInfo_image.pNext = NULL;
	vkMemoryAllocateInfo_image.allocationSize = vkMemoryRequirements_image.size;
	vkMemoryAllocateInfo_image.memoryTypeIndex = 0; //initial value before entering into loop

	for(uint32_t i = 0 ; i < vkPhysicalDeviceMemoryProperties.memoryTypeCount ; i++)
	{
		if(1==(vkMemoryRequirements_image.memoryTypeBits & 1))
		{
			if(vkPhysicalDeviceMemoryProperties.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT )
			{
				vkMemoryAllocateInfo_image.memoryTypeIndex = i;
				break;
			}
		}
		vkMemoryRequirements_image.memoryTypeBits >>= 1;
	}

	vkResult = vkAllocateMemory(vkDevice,&vkMemoryAllocateInfo_image,NULL,&vkDeviceMemory_texture);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createTexture():-Call to vkAllocateMemory() is failed for texture (%d)\n",vkResult);
		fflush(gpFile);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createTexture():-Call to vkAllocateMemory() succeeded for texture \n");
		fflush(gpFile);
	}

	vkResult = vkBindImageMemory(vkDevice,vkImage_texture,vkDeviceMemory_texture,0);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createTexture():-Call to vkBindImageMemory() is failed for texture (%d)\n",vkResult);
		fflush(gpFile);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createTexture():-Call to vkBindImageMemory() succeeded for texture \n");
		fflush(gpFile);
	}

	//Step 4:- //VERY IMPORTANT //core questions in terms of interview if company is working core in Vulkan
	//Send image transition layout to the vulkan/gpu before the actual staging buffer(from step 2) to
	//empty VkImage(from step 3) using PipelineBarrier
	/*
	 SUB STEP 1- Allocate Command Buffer
	 SUB STEP 2- Begin Command Buffer
	 SUB STEP 3- Actual CMD Operation
	 SUB STEP 4- End Command Buffer
	 SUB STEP 5- Submit the command buffer to queue.
	 SUB STEP 6- Wait till operations get complete. (vkQueueWaitIdle())
	 SUB STEP 7- Command Buffer freeing.
	*/
	
	VkCommandBufferAllocateInfo	 vkCommandBufferAllocateInfo_transition_image_layout;
	memset((void *)&vkCommandBufferAllocateInfo_transition_image_layout,0,sizeof(VkCommandBufferAllocateInfo));

	vkCommandBufferAllocateInfo_transition_image_layout.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
	vkCommandBufferAllocateInfo_transition_image_layout.pNext = NULL;
	//vkCommandBufferAllocateInfo.flags = 0;
	vkCommandBufferAllocateInfo_transition_image_layout.commandPool = vkCommandPool;
	vkCommandBufferAllocateInfo_transition_image_layout.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
	//primary and secondary there are only 2 types
	// primary buffer can be submitted and secondary buffer can be never get submitted, but they are called within the primary command buffers.
	vkCommandBufferAllocateInfo_transition_image_layout.commandBufferCount = 1;

	VkCommandBuffer vkCommandBuffer_transition_image_layout = VK_NULL_HANDLE;
	//SUB STEP 1- Allocate Command Buffer
	vkResult = vkAllocateCommandBuffers(vkDevice,&vkCommandBufferAllocateInfo_transition_image_layout,&vkCommandBuffer_transition_image_layout);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createTexture():- vkAllocateCommandBuffers() is failed for transition_image_layout. \n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createTexture():- vkAllocateCommandBuffers() succeeded for transition_image_layout.\n");
	}

	//SUB STEP 2- Begin Command Buffer
	VkCommandBufferBeginInfo vkCommandBufferBeginInfo_transition_image_layout;
	memset((void *)&vkCommandBufferBeginInfo_transition_image_layout,0,sizeof(VkCommandBufferBeginInfo));

	vkCommandBufferBeginInfo_transition_image_layout.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	vkCommandBufferBeginInfo_transition_image_layout.pNext = NULL;
	vkCommandBufferBeginInfo_transition_image_layout.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;//VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT 

	vkResult = vkBeginCommandBuffer(vkCommandBuffer_transition_image_layout,&vkCommandBufferBeginInfo_transition_image_layout);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createTexture():-Call to vkBeginCommandBuffer() is failed for transition_image_layout  %d\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createTexture():-Call to vkBeginCommandBuffer() succeeded for transition_image_layout \n");
	}

	//SUB STEP 3- Actual CMD Operation
	VkPipelineStageFlags vkPipelineStageFlags_source = 0;
	VkPipelineStageFlags vkPipelineStageFlags_destination = 0;
	VkImageMemoryBarrier vkImageMemoryBarrier;

	memset((void *)&vkImageMemoryBarrier,0,sizeof(VkImageMemoryBarrier));

	vkImageMemoryBarrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
	vkImageMemoryBarrier.pNext = NULL;
	vkImageMemoryBarrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	vkImageMemoryBarrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
	vkImageMemoryBarrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	vkImageMemoryBarrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	vkImageMemoryBarrier.image = vkImage_texture;
	vkImageMemoryBarrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	vkImageMemoryBarrier.subresourceRange.baseArrayLayer = 0;
	vkImageMemoryBarrier.subresourceRange.baseMipLevel = 0; 
	vkImageMemoryBarrier.subresourceRange.layerCount = 1;
	vkImageMemoryBarrier.subresourceRange.levelCount = 1;

	if( (VK_IMAGE_LAYOUT_UNDEFINED == vkImageMemoryBarrier.oldLayout) && (VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL == vkImageMemoryBarrier.newLayout))
	{
		vkImageMemoryBarrier.srcAccessMask = 0;
		vkImageMemoryBarrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
		vkPipelineStageFlags_source = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
		vkPipelineStageFlags_destination = VK_PIPELINE_STAGE_TRANSFER_BIT;
	}
	else if( ( VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL == vkImageMemoryBarrier.oldLayout ) && (VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL == vkImageMemoryBarrier.newLayout))
	{
		vkImageMemoryBarrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
		vkImageMemoryBarrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
		vkPipelineStageFlags_source = VK_PIPELINE_STAGE_TRANSFER_BIT;
		vkPipelineStageFlags_destination = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
	}
	else
	{
		fprintf(gpFile, "createTexture():- Unsupported texture layout transition!!! \n");
		vkResult = VK_ERROR_INITIALIZATION_FAILED;
		return vkResult;
	}

	vkCmdPipelineBarrier(vkCommandBuffer_transition_image_layout,vkPipelineStageFlags_source,vkPipelineStageFlags_destination,0,0,NULL,0,NULL,1,&vkImageMemoryBarrier);

	// SUB STEP 4- End Command Buffer
	vkResult = vkEndCommandBuffer(vkCommandBuffer_transition_image_layout);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createTexture():-Call to vkEndCommandBuffer() is failed for transition_image_layout  %d\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createTexture():-Call to vkEndCommandBuffer() succeeded for transition_image_layout \n");
	}

	// SUB STEP 5- Submit the command buffer to queue.
	VkSubmitInfo vkSubmitInfo_transition_image_layout;

	memset((void *)&vkSubmitInfo_transition_image_layout,0,sizeof(VkSubmitInfo));

	vkSubmitInfo_transition_image_layout.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	vkSubmitInfo_transition_image_layout.pNext = NULL;
	vkSubmitInfo_transition_image_layout.commandBufferCount = 1;
	vkSubmitInfo_transition_image_layout.pCommandBuffers = &vkCommandBuffer_transition_image_layout;

	vkResult = vkQueueSubmit(vkQueue,1,&vkSubmitInfo_transition_image_layout,VK_NULL_HANDLE);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createTexture():- VkQueueSubmit():- is failed  for transition_image_layout %d \n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createTexture():- VkQueueSubmit():- succeeded  for transition_image_layout  \n");
	}

	// SUB STEP 6- Wait till operations get complete. (vkQueueWaitIdle())
	vkResult = vkQueueWaitIdle(vkQueue);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createTexture():- vkQueueWaitIdle():- is failed for transition_image_layout %d \n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createTexture():- vkQueueWaitIdle():- succeeded for transition_image_layout  \n");
	}

	// SUB STEP 7- Command Buffer freeing.
	if(vkCommandBuffer_transition_image_layout)
	{
		vkFreeCommandBuffers(vkDevice,vkCommandPool,1,&vkCommandBuffer_transition_image_layout);
		vkCommandBuffer_transition_image_layout = VK_NULL_HANDLE;
		fprintf(gpFile, "createVertexBuffer():-vkFreeCommandBuffers() succeeded!! \n");
	}

	//Step 5 
	//Now actually copy the image data from staging buffer to the empty vkImage
	VkCommandBufferAllocateInfo	 vkCommandBufferAllocateInfo_buffer_to_image_copy;
	memset((void *)&vkCommandBufferAllocateInfo_buffer_to_image_copy,0,sizeof(VkCommandBufferAllocateInfo));

	vkCommandBufferAllocateInfo_buffer_to_image_copy.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
	vkCommandBufferAllocateInfo_buffer_to_image_copy.pNext = NULL;
	//vkCommandBufferAllocateInfo.flags = 0;
	vkCommandBufferAllocateInfo_buffer_to_image_copy.commandPool = vkCommandPool;
	vkCommandBufferAllocateInfo_buffer_to_image_copy.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
	//primary and secondary there are only 2 types
	// primary buffer can be submitted and secondary buffer can be never get submitted, but they are called within the primary command buffers.
	vkCommandBufferAllocateInfo_buffer_to_image_copy.commandBufferCount = 1;

	VkCommandBuffer vkCommandBuffer_buffer_to_image_copy = VK_NULL_HANDLE;

	vkResult = vkAllocateCommandBuffers(vkDevice,&vkCommandBufferAllocateInfo_buffer_to_image_copy,&vkCommandBuffer_buffer_to_image_copy);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createTexture():- vkAllocateCommandBuffers() is failed for buffer_to_image_copy. \n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createTexture():- vkAllocateCommandBuffers() succeeded for buffer_to_image_copy.\n");
	}

	VkCommandBufferBeginInfo vkCommandBufferBeginInfo_buffer_to_image_copy;
	memset((void *)&vkCommandBufferBeginInfo_buffer_to_image_copy,0,sizeof(VkCommandBufferBeginInfo));

	vkCommandBufferBeginInfo_buffer_to_image_copy.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	vkCommandBufferBeginInfo_buffer_to_image_copy.pNext = NULL;
	vkCommandBufferBeginInfo_buffer_to_image_copy.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;//VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT 

	vkResult = vkBeginCommandBuffer(vkCommandBuffer_buffer_to_image_copy,&vkCommandBufferBeginInfo_buffer_to_image_copy);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createTexture():-Call to vkBeginCommandBuffer() is failed for buffer_to_image_copy  %d\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createTexture():-Call to vkBeginCommandBuffer() succeeded for buffer_to_image_copy \n");
	}

	VkBufferImageCopy vkBufferImageCopy;
	memset((void *)&vkBufferImageCopy,0,sizeof(VkBufferImageCopy));

	vkBufferImageCopy.bufferOffset = 0;
	vkBufferImageCopy.bufferRowLength = 0;
	vkBufferImageCopy.bufferImageHeight = 0;
	vkBufferImageCopy.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	vkBufferImageCopy.imageSubresource.mipLevel = 0;
	vkBufferImageCopy.imageSubresource.baseArrayLayer = 0;
	vkBufferImageCopy.imageSubresource.layerCount = 1;
	vkBufferImageCopy.imageOffset.x = 0;
	vkBufferImageCopy.imageOffset.y = 0;
	vkBufferImageCopy.imageOffset.z = 0;
	vkBufferImageCopy.imageExtent.width = texture_width;
	vkBufferImageCopy.imageExtent.height = texture_height;
	vkBufferImageCopy.imageExtent.depth = 1;

	//SUB STEP 3- Actual CMD Operation
	vkCmdCopyBufferToImage(vkCommandBuffer_buffer_to_image_copy,vkBuffer_stagingBuffer,vkImage_texture,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&vkBufferImageCopy);
	
	vkResult = vkEndCommandBuffer(vkCommandBuffer_buffer_to_image_copy);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createTexture():-Call to vkEndCommandBuffer() is failed for buffer_to_image_copy  %d\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createTexture():-Call to vkEndCommandBuffer() succeeded for transitionbuffer_to_image_copy_image_layout \n");
	}

	// SUB STEP 5- Submit the command buffer to queue.
	VkSubmitInfo vkSubmitInfo_buffer_to_image_copy;

	memset((void *)&vkSubmitInfo_buffer_to_image_copy,0,sizeof(VkSubmitInfo));

	vkSubmitInfo_buffer_to_image_copy.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	vkSubmitInfo_buffer_to_image_copy.pNext = NULL;
	vkSubmitInfo_buffer_to_image_copy.commandBufferCount = 1;
	vkSubmitInfo_buffer_to_image_copy.pCommandBuffers = &vkCommandBuffer_buffer_to_image_copy;

	vkResult = vkQueueSubmit(vkQueue,1,&vkSubmitInfo_buffer_to_image_copy,VK_NULL_HANDLE);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createTexture():- VkQueueSubmit():- is failed  for buffer_to_image_copy %d \n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createTexture():- VkQueueSubmit():- succeeded  for buffer_to_image_copy  \n");
	}

	// SUB STEP 6- Wait till operations get complete. (vkQueueWaitIdle())
	vkResult = vkQueueWaitIdle(vkQueue);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createTexture():- vkQueueWaitIdle():- is failed for buffer_to_image_copy %d \n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createTexture():- vkQueueWaitIdle():- succeeded for buffer_to_image_copy  \n");
	}

	// SUB STEP 7- Command Buffer freeing.
	if(vkCommandBuffer_buffer_to_image_copy)
	{
		vkFreeCommandBuffers(vkDevice,vkCommandPool,1,&vkCommandBuffer_buffer_to_image_copy);
		vkCommandBuffer_buffer_to_image_copy = VK_NULL_HANDLE;
		fprintf(gpFile, "createVertexBuffer():-vkFreeCommandBuffers() succeeded!! for buffer_to_image_copy \n");
	}

	//Step 6
	memset((void *)&vkCommandBufferAllocateInfo_transition_image_layout,0,sizeof(VkCommandBufferAllocateInfo));

	vkCommandBufferAllocateInfo_transition_image_layout.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
	vkCommandBufferAllocateInfo_transition_image_layout.pNext = NULL;
	//vkCommandBufferAllocateInfo.flags = 0;
	vkCommandBufferAllocateInfo_transition_image_layout.commandPool = vkCommandPool;
	vkCommandBufferAllocateInfo_transition_image_layout.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
	//primary and secondary there are only 2 types
	// primary buffer can be submitted and secondary buffer can be never get submitted, but they are called within the primary command buffers.
	vkCommandBufferAllocateInfo_transition_image_layout.commandBufferCount = 1;

	//SUB STEP 1- Allocate Command Buffer
	vkResult = vkAllocateCommandBuffers(vkDevice,&vkCommandBufferAllocateInfo_transition_image_layout,&vkCommandBuffer_transition_image_layout);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createTexture():- vkAllocateCommandBuffers() is failed for transition_image_layout. \n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createTexture():- vkAllocateCommandBuffers() succeeded for transition_image_layout.\n");
	}

	//SUB STEP 2- Begin Command Buffer

	memset((void *)&vkCommandBufferBeginInfo_transition_image_layout,0,sizeof(VkCommandBufferBeginInfo));

	vkCommandBufferBeginInfo_transition_image_layout.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	vkCommandBufferBeginInfo_transition_image_layout.pNext = NULL;
	vkCommandBufferBeginInfo_transition_image_layout.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;//VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT 

	vkResult = vkBeginCommandBuffer(vkCommandBuffer_transition_image_layout,&vkCommandBufferBeginInfo_transition_image_layout);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createTexture():-Call to vkBeginCommandBuffer() is failed for transition_image_layout  %d\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createTexture():-Call to vkBeginCommandBuffer() succeeded for transition_image_layout \n");
	}

	//SUB STEP 3- Actual CMD Operation

	memset((void *)&vkImageMemoryBarrier,0,sizeof(VkImageMemoryBarrier));

	vkImageMemoryBarrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
	vkImageMemoryBarrier.pNext = NULL;
	vkImageMemoryBarrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
	vkImageMemoryBarrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
	vkImageMemoryBarrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	vkImageMemoryBarrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	vkImageMemoryBarrier.image = vkImage_texture;
	vkImageMemoryBarrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	vkImageMemoryBarrier.subresourceRange.baseArrayLayer = 0;
	vkImageMemoryBarrier.subresourceRange.baseMipLevel = 0; 
	vkImageMemoryBarrier.subresourceRange.layerCount = 1;
	vkImageMemoryBarrier.subresourceRange.levelCount = 1;

	if( (VK_IMAGE_LAYOUT_UNDEFINED == vkImageMemoryBarrier.oldLayout) && (VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL == vkImageMemoryBarrier.newLayout))
	{
		vkImageMemoryBarrier.srcAccessMask = 0;
		vkImageMemoryBarrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
		vkPipelineStageFlags_source = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
		vkPipelineStageFlags_destination = VK_PIPELINE_STAGE_TRANSFER_BIT;
	}
	else if( ( VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL == vkImageMemoryBarrier.oldLayout ) && (VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL == vkImageMemoryBarrier.newLayout))
	{
		vkImageMemoryBarrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
		vkImageMemoryBarrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
		vkPipelineStageFlags_source = VK_PIPELINE_STAGE_TRANSFER_BIT;
		vkPipelineStageFlags_destination = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
	}
	else
	{
		fprintf(gpFile, "createTexture():- Unsupported texture layout transition for the second type!!! \n");
		vkResult = VK_ERROR_INITIALIZATION_FAILED;
		return vkResult;
	}

	vkCmdPipelineBarrier(vkCommandBuffer_transition_image_layout,vkPipelineStageFlags_source,vkPipelineStageFlags_destination,0,0,NULL,0,NULL,1,&vkImageMemoryBarrier);

	// SUB STEP 4- End Command Buffer
	vkResult = vkEndCommandBuffer(vkCommandBuffer_transition_image_layout);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createTexture():-Call to vkEndCommandBuffer() is failed for transition_image_layout  %d\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createTexture():-Call to vkEndCommandBuffer() succeeded for transition_image_layout \n");
	}

	// SUB STEP 5- Submit the command buffer to queue.

	memset((void *)&vkSubmitInfo_transition_image_layout,0,sizeof(VkSubmitInfo));

	vkSubmitInfo_transition_image_layout.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	vkSubmitInfo_transition_image_layout.pNext = NULL;
	vkSubmitInfo_transition_image_layout.commandBufferCount = 1;
	vkSubmitInfo_transition_image_layout.pCommandBuffers = &vkCommandBuffer_transition_image_layout;

	vkResult = vkQueueSubmit(vkQueue,1,&vkSubmitInfo_transition_image_layout,VK_NULL_HANDLE);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createTexture():- VkQueueSubmit():- is failed  for transition_image_layout %d \n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createTexture():- VkQueueSubmit():- succeeded  for transition_image_layout  \n");
	}

	// SUB STEP 6- Wait till operations get complete. (vkQueueWaitIdle())
	vkResult = vkQueueWaitIdle(vkQueue);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createTexture():- vkQueueWaitIdle():- is failed for transition_image_layout %d \n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createTexture():- vkQueueWaitIdle():- succeeded for transition_image_layout  \n");
	}

	// SUB STEP 7- Command Buffer freeing.
	if(vkCommandBuffer_transition_image_layout)
	{
		vkFreeCommandBuffers(vkDevice,vkCommandPool,1,&vkCommandBuffer_transition_image_layout);
		vkCommandBuffer_transition_image_layout = VK_NULL_HANDLE;
		fprintf(gpFile, "createTexture():-vkFreeCommandBuffers() succeeded!! \n");
	}

	//Step 7
	//Uninitialize
	if(vkBuffer_stagingBuffer)
	{
		vkDestroyBuffer(vkDevice,vkBuffer_stagingBuffer,NULL);
		vkBuffer_stagingBuffer = VK_NULL_HANDLE;
		fprintf(gpFile, "createTexture():-vkDestroyMemory() free \n");
	}

	if(vkDeviceMemory_stagingBuffer)
	{
		vkFreeMemory(vkDevice,vkDeviceMemory_stagingBuffer,NULL);
		vkDeviceMemory_stagingBuffer = VK_NULL_HANDLE;
		fprintf(gpFile, "createTexture():-vkFreeMemory() free \n");
	}

	//Step 8 
	// Create Image View for above Image
	VkImageViewCreateInfo vkImageViewCreateInfo;

	memset((void *)&vkImageViewCreateInfo,0,sizeof(VkImageViewCreateInfo));

	vkImageViewCreateInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
	vkImageViewCreateInfo.pNext = NULL;
	vkImageViewCreateInfo.flags = 0;
	vkImageViewCreateInfo.format = VK_FORMAT_R8G8B8A8_SRGB;
	vkImageViewCreateInfo.components.r = VK_COMPONENT_SWIZZLE_R; //components is of VkComponentMapping structure type //LIGHTS LA in RTR 
  	vkImageViewCreateInfo.components.g = VK_COMPONENT_SWIZZLE_G;
  	vkImageViewCreateInfo.components.b = VK_COMPONENT_SWIZZLE_B;
  	vkImageViewCreateInfo.components.a = VK_COMPONENT_SWIZZLE_A;
	//VkComponentSwizzle enum https://registry.khronos.org/vulkan/specs/latest/man/html/VkComponentSwizzle.html

  	vkImageViewCreateInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; // (DirectX 12 madhe aayushyacha anta kadhi yeil as vichar karaila lavto/in ray tracing sanyas gheila lavto)
  	//subresourceRange is member of VkImageSubresourceRange https://registry.khronos.org/vulkan/specs/latest/man/html/VkImageSubresourceRange.html
  	//aspectMask is enum 
  	//aspectMask:--whch part of Image or whole of the Image is going to be affected by image barrier.
 	vkImageViewCreateInfo.subresourceRange.baseMipLevel = 0;
  	vkImageViewCreateInfo.subresourceRange.levelCount = 1;
  	vkImageViewCreateInfo.subresourceRange.baseArrayLayer = 0;
  	vkImageViewCreateInfo.subresourceRange.layerCount = 1;
  	vkImageViewCreateInfo.viewType = VK_IMAGE_VIEW_TYPE_2D; //VkImageViewType enum (https://registry.khronos.org/vulkan/specs/latest/man/html/VkImageViewType.html)
	vkImageViewCreateInfo.image = vkImage_texture;

  	vkResult = vkCreateImageView(vkDevice,&vkImageViewCreateInfo,NULL,&vkImageView_texture);
  	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createTexture():- vkCreateImageView() for texture is failed %d\n",vkResult);
		fflush(gpFile);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createTexture():- VkCreateImageView() for texture succeeded.\n");
		fflush(gpFile);
	}

	//Step 9
	//Create Texture Sampler for above image

	VkSamplerCreateInfo vkSamplerCreateInfo;

	memset((void *)&vkSamplerCreateInfo,0,sizeof(VkSamplerCreateInfo));

	vkSamplerCreateInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
	vkSamplerCreateInfo.pNext = NULL;
	vkSamplerCreateInfo.magFilter = VK_FILTER_LINEAR;
	vkSamplerCreateInfo.minFilter = VK_FILTER_LINEAR;
	vkSamplerCreateInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
	vkSamplerCreateInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
	vkSamplerCreateInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
	vkSamplerCreateInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;		
	vkSamplerCreateInfo.anisotropyEnable = VK_FALSE;
	vkSamplerCreateInfo.maxAnisotropy = 16; //red book madhe ahe 16 //we need to recreate at resize if this needed
	vkSamplerCreateInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
	vkSamplerCreateInfo.unnormalizedCoordinates = VK_FALSE;
	vkSamplerCreateInfo.compareEnable = VK_FALSE;
	vkSamplerCreateInfo.compareOp = VK_COMPARE_OP_ALWAYS;

	vkResult = vkCreateSampler(vkDevice,&vkSamplerCreateInfo,NULL,&vkSampler_texture);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createTexture():- vkCreateSampler() for sampler texture is failed %d\n",vkResult);
		fflush(gpFile);
		if(gltfData)
		{
			cgltf_free(gltfData);
			gltfData = NULL;
			fprintf(gpFile, "createTexture():- cgltf_free() is called for gltfData.\n");
		}

		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createTexture():- vkCreateSampler() for sampler texture succeeded.\n");
		fflush(gpFile);

		if(gltfData)
		{
			cgltf_free(gltfData);
			gltfData = NULL;
			fprintf(gpFile, "createTexture():- cgltf_free() is called for gltfData.\n");
		}
		fflush(gpFile);
	}



	return vkResult;
}

VkResult createUniformBuffer(void)
{
	//function declarations
	VkResult updateUniformBuffer(void);

	//variable decalarations
	VkResult vkResult = VK_SUCCESS;


	//code
	VkBufferCreateInfo vkBufferCreateInfo;

	memset((void *)&vkBufferCreateInfo,0,sizeof(VkBufferCreateInfo));

	vkBufferCreateInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	vkBufferCreateInfo.pNext = NULL;
	vkBufferCreateInfo.flags = 0;//Valid flags are used in scatter buffer.(used in sparse buffers)
	vkBufferCreateInfo.size = sizeof(MyUniformData);
	vkBufferCreateInfo.usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT ;
	//sharingMode , queueFamilyCount ,  pQueueFamilyIndex --> used when ekch buffer shared use karaicha in multiple queue.
	//as we memset, so it is 0, so exclusive, exclusive means single queue sathi, and not to concurrent.

// In Vulkan, Memory allocation is not done in bytes but it is done in regions, the max number of regions should be minimum 4096.
//vulkan demands/recommends using small number of large sized allocations and use them repetatively for different resources.

	memset((void *)&uniformData,0,sizeof(UniformData));

	vkResult = vkCreateBuffer(vkDevice,&vkBufferCreateInfo,NULL,&uniformData.vkBuffer);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createUniformBuffer():-Call to VkCreateBuffer() is failed (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createUniformBuffer():-Call to VkCreateBuffer() succeeded \n");
	}

	VkMemoryRequirements vkMemoryRequirements;

	memset((void *)&vkMemoryRequirements,0,sizeof(VkMemoryRequirements));

	vkGetBufferMemoryRequirements(vkDevice,uniformData.vkBuffer,&vkMemoryRequirements);//no error checking.

	VkMemoryAllocateInfo vkMemoryAllocateInfo;

	memset((void *)&vkMemoryAllocateInfo,0,sizeof(VkMemoryAllocateInfo));

	vkMemoryAllocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	vkMemoryAllocateInfo.pNext = NULL;
	vkMemoryAllocateInfo.allocationSize = vkMemoryRequirements.size;
	vkMemoryAllocateInfo.memoryTypeIndex = 0; //initial value before entering into loop

	for(uint32_t i = 0 ; i < vkPhysicalDeviceMemoryProperties.memoryTypeCount ; i++)
	{
		if(1==(vkMemoryRequirements.memoryTypeBits & 1))
		{
			if(vkPhysicalDeviceMemoryProperties.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)
			{
				vkMemoryAllocateInfo.memoryTypeIndex = i;
				break;
			}
		}
		vkMemoryRequirements.memoryTypeBits >>= 1;
	}

	vkResult = vkAllocateMemory(vkDevice,&vkMemoryAllocateInfo,NULL,&uniformData.vkDeviceMemory);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createUniformBuffer():-Call to vkAllocateMemory() is failed (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createUniformBuffer():-Call to vkAllocateMemory() succeeded \n");
	}

//VkBindBufferMemory()--> It binds vulkan device memory handle wih the vulkan buffer object handle
	vkResult = vkBindBufferMemory(vkDevice,uniformData.vkBuffer,uniformData.vkDeviceMemory,0);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createUniformBuffer():-Call to vKBindBufferMemory() is failed (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createUniformBuffer():-Call to vKBindBufferMemory() succeeded \n");
	}

	//call updateUniformBuffer()
	vkResult = updateUniformBuffer();
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createUniformBuffer():-Call to updateUniformBuffer() is failed (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createUniformBuffer():-Call to updateUniformBuffer() succeeded \n");
	}

	return vkResult;
}


VkResult updateUniformBuffer(void)
{
	//Variable declaration
	VkResult vkResult = VK_SUCCESS;

	//code
	MyUniformData myUniformData;

	memset((void *)&myUniformData,0,sizeof(MyUniformData));

	//update matrices
	myUniformData.modelMatrix = glm::mat4(1.0);
	glm::mat4 translationMatrix = glm::mat4(1.0);
	translationMatrix = glm::translate(glm::mat4(1.0),glm::vec3(1.0,-1.0,-89.0));
	// glm::mat4 rotationMatrix_x = glm::mat4(1.0);
	// rotationMatrix_x = glm::rotate(glm::mat4(1.0),glm::radians(angle),glm::vec3(1.0,0.0,0.0));//x axis rotation
	glm::mat4 rotationMatrix_y = glm::mat4(1.0);
	rotationMatrix_y = glm::rotate(glm::mat4(1.0),glm::radians(angle),glm::vec3(0.0,1.0,0.0));//y axis rotation
	// glm::mat4 rotationMatrix_z = glm::mat4(1.0);
	// rotationMatrix_z = glm::rotate(glm::mat4(1.0),glm::radians(angle),glm::vec3(0.0,0.0,1.0));//z axis rotation
	glm::mat4 rotationMatrix = glm::mat4(1.0);
	// rotationMatrix = rotationMatrix_x * rotationMatrix_y * rotationMatrix_z;
	rotationMatrix = rotationMatrix_y ;

	glm::mat4 scaleMatrix = glm::mat4(1.0);
	scaleMatrix = glm::scale(glm::mat4(1.0),glm::vec3(0.05,0.05,0.05));
	myUniformData.viewMatrix = glm::mat4(1.0);
	myUniformData.modelMatrix = translationMatrix * scaleMatrix * rotationMatrix;
	//myUniformData.projectionMatrix = glm::mat4(1.0);
	glm::mat4 perspectiveProjectionMatrix = glm::mat4(1.0);


	perspectiveProjectionMatrix = glm::perspective(
			glm::radians(45.0), //fov , we do convert it in radians.
			(double)winWidth/(double)winHeight, //aspect ratio
			0.1,
			100.0
		);

	perspectiveProjectionMatrix[1][1] = perspectiveProjectionMatrix[1][1] * (-1.0); //official way to reverse y


	// if(winWidth <= winHeight)
	// {
	// 	orthographicProjectionMatrix = glm::ortho(
	// 		-100.0f,
	// 		100.0f,
	// 		-100.0f * ( (float)winHeight /(float) winWidth),
	// 		100.0f * ( (float)winHeight /(float) winWidth),
	// 		-100.0f,
	// 		100.0f
	// 		);
	// }
	// else
	// {
	// 	orthographicProjectionMatrix = glm::ortho(
	// 		-100.0f * ( (float)winWidth /(float) winHeight),
	// 		100.0f * ( (float)winWidth /(float) winHeight),
	// 		-100.0f, 
	// 		100.0f ,
	// 		-100.0f,
	// 		100.0f
	// 		);
	// }

	myUniformData.projectionMatrix = perspectiveProjectionMatrix;

	//Update lighting related uniform
	myUniformData.lightDiffuse[0] = 2.0f;
	myUniformData.lightDiffuse[1] = 2.0f;
	myUniformData.lightDiffuse[2] = 2.0f;
	myUniformData.lightDiffuse[3] = 1.0f;

	myUniformData.lightPosition[0] = 2.0f;
	myUniformData.lightPosition[1] = 2.0f;
	myUniformData.lightPosition[2] = 2.0f;
	myUniformData.lightPosition[3] = 1.0f;

	myUniformData.materialDiffuse[0] = 1.0f;
	myUniformData.materialDiffuse[1] = 1.0f;
	myUniformData.materialDiffuse[2] = 1.0f;
	myUniformData.materialDiffuse[3] = 1.0f;

	//update key press related uniform
	if(TRUE == bLight)
	{
		myUniformData.LKeyIsPressed = 1;
	}
	else{
		myUniformData.LKeyIsPressed = 0;
	}

	//Map Uniform Buffer
	void *data = NULL;

	//vkResult = vkMapMemory(vkDevice,uniformData.vkDeviceMemory,0,vkMemoryAllocateInfo.allocationSize,0,&data);
	vkResult = vkMapMemory(vkDevice,uniformData.vkDeviceMemory,0,sizeof(MyUniformData),0,&data);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "updateUniformBuffer():-Call to VkMapMemory() is failed (%d)\n",vkResult);
		return vkResult;
	}

	//Actually memory mapped I/O
	memcpy(data,&myUniformData,sizeof(MyUniformData));

	//VkUnmap memory
	vkUnmapMemory(vkDevice,uniformData.vkDeviceMemory);



	return vkResult;
}

//--

VkResult createShaders(void)//createShaderModules name pahije
{
	VkResult vkResult = VK_SUCCESS;

	//code
	//For Vertex Shader
	const char* szFileName = "Shader.vert.spv";
	FILE* fp = NULL;
	size_t size;

	fp = fopen(szFileName,"rb");
	if(NULL == fp)
	{
		fprintf(gpFile,"createShaders():- failed to open vertex shader spv file \n");
		vkResult = VK_ERROR_INITIALIZATION_FAILED;
		return vkResult;
	}
	else
	{
		fprintf(gpFile,"createShaders():- succeeded to open vertex shader spv file \n");
	}

	fseek(fp,0L,SEEK_END);

	size = ftell(fp);
	if(0 == size )
	{
		fprintf(gpFile,"createShaders():- Gave vertex shader spv file size as 0 \n");
		vkResult = VK_ERROR_INITIALIZATION_FAILED;
		return vkResult;
	}

	fseek(fp,0L,SEEK_SET);

	char* shaderData = (char *)malloc(sizeof(char) * size);
	size_t retVal = fread(shaderData,size,1,fp);
	if(1 != retVal )
	{
		fprintf(gpFile,"createShaders():- failed to read vertex shader spv file \n");
		vkResult = VK_ERROR_INITIALIZATION_FAILED;
		return vkResult;
	}
	else
	{
		fprintf(gpFile,"createShaders():- succeeded to open vertex shader spv file \n");
	}

	fclose(fp);

	VkShaderModuleCreateInfo vkShaderModuleCreateInfo;
	memset((void *)&vkShaderModuleCreateInfo,0,sizeof(VkShaderModuleCreateInfo));

	vkShaderModuleCreateInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
	vkShaderModuleCreateInfo.pNext = NULL;
	vkShaderModuleCreateInfo.flags = 0;//Reserved hence must be 0
	vkShaderModuleCreateInfo.codeSize = size;
	vkShaderModuleCreateInfo.pCode = (uint32_t *)shaderData;
	
	vkResult = vkCreateShaderModule(vkDevice,&vkShaderModuleCreateInfo,NULL,&vkShaderModule_vertex_shader);
	if(VK_SUCCESS !=  vkResult )
	{
		fprintf(gpFile,"createShaders():- failed to create shader module for vertex shader\n");
		vkResult = VK_ERROR_INITIALIZATION_FAILED;
		return vkResult;
	}
	else
	{
		fprintf(gpFile,"createShaders():- succeeded to create shader module for vertex shader\n");
	}

	if(shaderData)
	{
		free(shaderData);
		shaderData= NULL;
	}

	fprintf(gpFile,"createShaders():- Vertex Shader Module successfully created.. \n");

	//For Fragment Shader
	szFileName = "Shader.frag.spv";
	fp = NULL;
	size = 0;
	
	fp = fopen(szFileName,"rb");
	if(NULL == fp)
	{
		fprintf(gpFile,"createShaders():- failed to open fragment shader spv file \n");
		vkResult = VK_ERROR_INITIALIZATION_FAILED;
		return vkResult;
	}
	else
	{
		fprintf(gpFile,"createShaders():- succeeded to open fragment shader spv file \n");
	}

	fseek(fp,0L,SEEK_END);

	size = ftell(fp);
	if(0 == size )
	{
		fprintf(gpFile,"createShaders():- Gave fragment shader spv file size as 0 \n");
		vkResult = VK_ERROR_INITIALIZATION_FAILED;
		return vkResult;
	}

	fseek(fp,0L,SEEK_SET);

	shaderData = (char *)malloc(sizeof(char) * size);
	retVal = fread(shaderData,size,1,fp);
	if(1 != retVal )
	{
		fprintf(gpFile,"createShaders():- failed to read fragment shader spv file \n");
		vkResult = VK_ERROR_INITIALIZATION_FAILED;
		return vkResult;
	}
	else
	{
		fprintf(gpFile,"createShaders():- succeeded to open fragment shader spv file \n");
	}

	fclose(fp);

	memset((void *)&vkShaderModuleCreateInfo,0,sizeof(VkShaderModuleCreateInfo));

	vkShaderModuleCreateInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
	vkShaderModuleCreateInfo.pNext = NULL;
	vkShaderModuleCreateInfo.flags = 0;//Reserved hence must be 0
	vkShaderModuleCreateInfo.codeSize = size;
	vkShaderModuleCreateInfo.pCode = (uint32_t *)shaderData;
	
	vkResult = vkCreateShaderModule(vkDevice,&vkShaderModuleCreateInfo,NULL,&vkShaderModule_fragment_shader);
	if(VK_SUCCESS !=  vkResult )
	{
		fprintf(gpFile,"createShaders():- failed to create shader module for fragment shader\n");
		vkResult = VK_ERROR_INITIALIZATION_FAILED;
		return vkResult;
	}
	else
	{
		fprintf(gpFile,"createShaders():- succeeded to create shader module for fragment shader\n");
	}

	if(shaderData)
	{
		free(shaderData);
		shaderData= NULL;
	}

	fprintf(gpFile,"createShaders():- Fragment Shader Module successfully created.. \n");


	return vkResult;
}

VkResult createDescriptorSetLayout(void)
{
	VkResult vkResult = VK_SUCCESS;

	//Initialize descriptor set binding.
	VkDescriptorSetLayoutBinding vkDescriptorSetLayoutBinding_array[2];//0th is uniform and 1st is for texture image

	memset((void *)&vkDescriptorSetLayoutBinding_array,0,sizeof(VkDescriptorSetLayoutBinding) * _ARRAYSIZE(vkDescriptorSetLayoutBinding_array));

	//0th is MVP uniform
	vkDescriptorSetLayoutBinding_array[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER ;
	vkDescriptorSetLayoutBinding_array[0].binding = 0 ; //this is related to 0 binding in vertex shader.
	vkDescriptorSetLayoutBinding_array[0].descriptorCount = 1;
	vkDescriptorSetLayoutBinding_array[0].stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
	vkDescriptorSetLayoutBinding_array[0].pImmutableSamplers = NULL;

	vkDescriptorSetLayoutBinding_array[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER ;
	vkDescriptorSetLayoutBinding_array[1].binding = 1 ; //this is related to 0 binding in vertex shader.
	vkDescriptorSetLayoutBinding_array[1].descriptorCount = 1;
	vkDescriptorSetLayoutBinding_array[1].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
	vkDescriptorSetLayoutBinding_array[1].pImmutableSamplers = NULL;

	VkDescriptorSetLayoutCreateInfo vkDescriptorSetLayoutCreateInfo;

	memset((void *)&vkDescriptorSetLayoutCreateInfo,0,sizeof(VkDescriptorSetLayoutCreateInfo));

	vkDescriptorSetLayoutCreateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
	vkDescriptorSetLayoutCreateInfo.pNext = NULL;
	vkDescriptorSetLayoutCreateInfo.flags = 0; //reserved.
	vkDescriptorSetLayoutCreateInfo.bindingCount =_ARRAYSIZE(vkDescriptorSetLayoutBinding_array);
	vkDescriptorSetLayoutCreateInfo.pBindings = vkDescriptorSetLayoutBinding_array;


	//pBindings is array of struct VkDescriptorSetLayoutBinding , having 5 members 
	// 1. uint32_t binding --> an integer value were you want to bind the descriptor set.
	// 2. VkDescriptorType descriptorType;
	// 3. uint32_t descriptorCount;
	// 4. VkShaderStageFlags stageFlags;
    // 5. const VkSampler* pImmutableSamplers;

	vkResult = vkCreateDescriptorSetLayout(vkDevice,&vkDescriptorSetLayoutCreateInfo,NULL,&vkDescriptorSetLayout);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createDescriptorSetLayout():-Call to vkCreateDescriptorSetLayout() is failed (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createDescriptorSetLayout():-Call to vkCreateDescriptorSetLayout() succeeded \n");
	}

	return vkResult;
}

VkResult createPipelineLayout(void)
{
	VkResult vkResult = VK_SUCCESS;

	VkPipelineLayoutCreateInfo vkPipelineLayoutCreateInfo;

	memset((void *)&vkPipelineLayoutCreateInfo,0,sizeof(VkPipelineLayoutCreateInfo));

	vkPipelineLayoutCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
	vkPipelineLayoutCreateInfo.pNext = NULL;
	vkPipelineLayoutCreateInfo.flags = 0 ; //reserved.
	vkPipelineLayoutCreateInfo.setLayoutCount = 1;
	vkPipelineLayoutCreateInfo.pSetLayouts = &vkDescriptorSetLayout;
	vkPipelineLayoutCreateInfo.pushConstantRangeCount = 0;
	vkPipelineLayoutCreateInfo.pPushConstantRanges = NULL;

	vkResult = vkCreatePipelineLayout(vkDevice,&vkPipelineLayoutCreateInfo,NULL,&vkPipelineLayout);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createPipelineLayout():-Call to vkCreatePipelineLayout() is failed (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createPipelineLayout():-Call to vkCreatePipelineLayout() succeeded \n");
	}

	return vkResult;
}

VkResult createDescriptorPool(void)
{
	VkResult vkResult = VK_SUCCESS;

	//code
	//before creating actua descriptor pool, vulkan accepts descriptor pool size.
		VkDescriptorPoolSize vkDescriptorPoolSize_array[2];//1 for mvp UBO and second for texture sampler

	memset((void *)&vkDescriptorPoolSize_array,0,sizeof(VkDescriptorPoolSize) * _ARRAYSIZE(vkDescriptorPoolSize_array));

	//MVP uniform
	vkDescriptorPoolSize_array[0].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
	vkDescriptorPoolSize_array[0].descriptorCount = 1;

	//texture sampler
	vkDescriptorPoolSize_array[1].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	vkDescriptorPoolSize_array[1].descriptorCount = 1;

	//create the pool
	VkDescriptorPoolCreateInfo vkDescriptorPoolCreateInfo;

	memset((void *)&vkDescriptorPoolCreateInfo,0,sizeof(VkDescriptorPoolCreateInfo));

	vkDescriptorPoolCreateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO ;
	vkDescriptorPoolCreateInfo.pNext = NULL;
	vkDescriptorPoolCreateInfo.flags = 0;
	vkDescriptorPoolCreateInfo.poolSizeCount = _ARRAYSIZE(vkDescriptorPoolSize_array); //poolsize structure cha count used above (vkDescriptorPoolSize). 
	vkDescriptorPoolCreateInfo.pPoolSizes = vkDescriptorPoolSize_array;
	vkDescriptorPoolCreateInfo.maxSets = 2; //Sirancha Chalela ahe.. //validation yeu shakta


	vkResult = vkCreateDescriptorPool(vkDevice,&vkDescriptorPoolCreateInfo,NULL,&vkDescriptorPool);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createDescriptorPool():-Call to vkCreateDescriptorPool() is failed (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createDescriptorPool():-Call to vkCreateDescriptorPool() succeeded \n");
	}


	return vkResult;
}

VkResult createDescriptorSet(void)
{
	VkResult vkResult = VK_SUCCESS;

	//code
	//initalize descriptor set allocate info

	VkDescriptorSetAllocateInfo vkDescriptorSetAllocateInfo;

	memset((void *)&vkDescriptorSetAllocateInfo,0,sizeof(VkDescriptorSetAllocateInfo));

	vkDescriptorSetAllocateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO ;
	vkDescriptorSetAllocateInfo.pNext = NULL;
	vkDescriptorSetAllocateInfo.descriptorPool = vkDescriptorPool;
	vkDescriptorSetAllocateInfo.descriptorSetCount = 1 ;
	vkDescriptorSetAllocateInfo.pSetLayouts = &vkDescriptorSetLayout;

	vkResult = vkAllocateDescriptorSets(vkDevice,&vkDescriptorSetAllocateInfo,&vkDescriptorSet);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createDescriptorSet():-Call to vkAllocateDescriptorSets() is failed (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createDescriptorSet():-Call to vkAllocateDescriptorSets() succeeded \n");
	}


	//Describe whether we want buffer as uniform or image as uniform
	//This is for Uniform buffer
	VkDescriptorBufferInfo vkDescriptorBufferInfo ;

	memset((void *)&vkDescriptorBufferInfo,0,sizeof(VkDescriptorBufferInfo));

	vkDescriptorBufferInfo.buffer = uniformData.vkBuffer;
	vkDescriptorBufferInfo.offset = 0; 
	vkDescriptorBufferInfo.range = sizeof(MyUniformData);

	//Now update the above descriptor set directly to the shader
	//There are two ways to update
	//1. Writing directly to shaders.
	//2. Copying from one shader to another shader.
	//We will prefer directly writing to the shader, this requires initialization of following structure.

	//for texture image and sampler
	VkDescriptorImageInfo vkDescriptorImageInfo;

	memset((void *)&vkDescriptorImageInfo,0,sizeof(VkDescriptorImageInfo));

	vkDescriptorImageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
	vkDescriptorImageInfo.imageView = vkImageView_texture;
	vkDescriptorImageInfo.sampler = vkSampler_texture;

	VkWriteDescriptorSet vkWriteDescriptorSet_array[2];//for above two structures, bufferinfo and imageinfo

	memset((void *)&vkWriteDescriptorSet_array,0,sizeof(VkWriteDescriptorSet)* _ARRAYSIZE(vkWriteDescriptorSet_array));

	vkWriteDescriptorSet_array[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
	vkWriteDescriptorSet_array[0].dstSet = vkDescriptorSet;
	vkWriteDescriptorSet_array[0].dstArrayElement = 0;
	vkWriteDescriptorSet_array[0].descriptorCount = 1;
	vkWriteDescriptorSet_array[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
	vkWriteDescriptorSet_array[0].pBufferInfo = &vkDescriptorBufferInfo;
	vkWriteDescriptorSet_array[0].pImageInfo = NULL;
	vkWriteDescriptorSet_array[0].pTexelBufferView = NULL;
	vkWriteDescriptorSet_array[0].dstBinding = 0; //our uniform is at binding 0 index in vertex shader.
	
	vkWriteDescriptorSet_array[1].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
	vkWriteDescriptorSet_array[1].dstSet = vkDescriptorSet;
	vkWriteDescriptorSet_array[1].dstArrayElement = 0;
	vkWriteDescriptorSet_array[1].descriptorCount = 1;
	vkWriteDescriptorSet_array[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	vkWriteDescriptorSet_array[1].pBufferInfo = NULL;
	vkWriteDescriptorSet_array[1].pImageInfo = &vkDescriptorImageInfo;
	vkWriteDescriptorSet_array[1].pTexelBufferView = NULL;
	vkWriteDescriptorSet_array[1].dstBinding = 1; 

	vkUpdateDescriptorSets(vkDevice,_ARRAYSIZE(vkWriteDescriptorSet_array),vkWriteDescriptorSet_array,0,NULL);
	
	fprintf(gpFile, "createDescriptorSet():-vkUpdateDescriptorSets() succeeded \n");
	fflush(gpFile);


	return vkResult;
}


VkResult createRenderPass(void)
{
	VkResult vkResult = VK_SUCCESS;

	//Render pass is made up of multiple sub passes.

	//Step 1:
	//Declare and initialize VkAttachmentDescription structure.

	VkAttachmentDescription  vkAttachmentDescription_array[2];
	memset((void *)vkAttachmentDescription_array,0,sizeof(VkAttachmentDescription) * _ARRAYSIZE(vkAttachmentDescription_array));

	//for color
	vkAttachmentDescription_array[0].flags = 0;
	vkAttachmentDescription_array[0].format = vkFormat_color;
	vkAttachmentDescription_array[0].samples = VK_SAMPLE_COUNT_1_BIT;
	vkAttachmentDescription_array[0].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;//When we enter , what to do about data
	vkAttachmentDescription_array[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE;//When we leave , what to do about data
	vkAttachmentDescription_array[0].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;//depth and stencil for both, though it is said only stencil in member name.
	vkAttachmentDescription_array[0].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
	vkAttachmentDescription_array[0].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; //Image's data(arrangement) when we enter.
	vkAttachmentDescription_array[0].finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR; //Image's data(arrangement) when we leave.

	
	//for depth
	vkAttachmentDescription_array[1].flags = 0;
	vkAttachmentDescription_array[1].format = vkFormat_depth ;
	vkAttachmentDescription_array[1].samples = VK_SAMPLE_COUNT_1_BIT;
	vkAttachmentDescription_array[1].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	vkAttachmentDescription_array[1].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	vkAttachmentDescription_array[1].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
	vkAttachmentDescription_array[1].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
	vkAttachmentDescription_array[1].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; 
	vkAttachmentDescription_array[1].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL; 


	//Step2:
	//Declare and initialize VkAttachmentReference structure.

	//For color
	VkAttachmentReference vkAttachmentReference_color;
	memset((void *)&vkAttachmentReference_color,0,sizeof(vkAttachmentReference_color));

	vkAttachmentReference_color.attachment = 0;// 0 doesn't mean 0, but 0th attachment in above, we are refering the 0th attachment , i.e color attachment.
	vkAttachmentReference_color.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

	//For depth
	VkAttachmentReference vkAttachmentReference_depth;
	memset((void *)&vkAttachmentReference_depth,0,sizeof(vkAttachmentReference_depth));

	vkAttachmentReference_depth.attachment = 1;// 1st attachment, we are refering the 1st attachment , i.e depth attachment.
	vkAttachmentReference_depth.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;



	//Step 3:
	//Declare and initialize VkSubpassDescription structure.
	VkSubpassDescription vkSubpassDescription;
	memset((void *)&vkSubpassDescription,0,sizeof(VkSubpassDescription));

	vkSubpassDescription.flags = 0;
	vkSubpassDescription.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
	//input attachment, color attachment ,depth stencil attachment,resolved attachment(used in multisampling),preserved attachment(across subpass, info. which is not to be changed )
	//opengl madhe framebuffer, ithe render pass karto.
	vkSubpassDescription.inputAttachmentCount = 0;
	vkSubpassDescription.pInputAttachments = NULL;
	vkSubpassDescription.colorAttachmentCount = 1; //This count should be the count of vkAttachmentReference used for color and not vkAttachment_description count. //RECOMENDED CHANGE for DEPTH
	//colorAttachmentCount to set to 1, this is 1 of the 2 changes which are not specifically for depth but are recommended not part of depth though.
	vkSubpassDescription.pColorAttachments = &vkAttachmentReference_color;
	vkSubpassDescription.pResolveAttachments = NULL;
	vkSubpassDescription.pDepthStencilAttachment = &vkAttachmentReference_depth;
	vkSubpassDescription.preserveAttachmentCount = 0;
	vkSubpassDescription.pPreserveAttachments = NULL;

	//Step 4:
	//Declare and initialize VkRenderPassCreateInfo structure.
	VkRenderPassCreateInfo vkRenderPassCreateInfo;
	memset((void *) &vkRenderPassCreateInfo,0,sizeof(VkRenderPassCreateInfo));

	vkRenderPassCreateInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
	vkRenderPassCreateInfo.pNext = NULL;
	vkRenderPassCreateInfo.flags = 0;
	vkRenderPassCreateInfo.attachmentCount = _ARRAYSIZE(vkAttachmentDescription_array);
	vkRenderPassCreateInfo.pAttachments = vkAttachmentDescription_array;
	vkRenderPassCreateInfo.subpassCount = 1;
	vkRenderPassCreateInfo.pSubpasses = &vkSubpassDescription;
	vkRenderPassCreateInfo.dependencyCount = 0;
	vkRenderPassCreateInfo.pDependencies = NULL;


	vkResult = vkCreateRenderPass(vkDevice,&vkRenderPassCreateInfo,NULL,&vkRenderPass);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createRenderPass():-Call to vkCreateRenderPass() is failed (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createRenderPass():-Call to vkCreateRenderPass() succeeded \n");
	}



	return vkResult;
}

VkResult createPipeline(void)
{
	VkResult vkResult = VK_SUCCESS;

	//code
	
	//State 1 : PIPELINE STATE OBJECT

	//VkVertexInputBindingDescription --> FOR VERTEX DATA RELATED 
	VkVertexInputBindingDescription vkVertexInputBindingDescription_array[3];//1 for vposition, ahead will be used to color, texcoord etc.
	memset((void *) vkVertexInputBindingDescription_array,0,sizeof(VkVertexInputBindingDescription) * _ARRAYSIZE(vkVertexInputBindingDescription_array));
	
	//for position
	vkVertexInputBindingDescription_array[0].binding = 0;
	vkVertexInputBindingDescription_array[0].stride = sizeof(float) * 3;//Vertex coordinates madhla kiti ne jump karaicha 
	vkVertexInputBindingDescription_array[0].inputRate = VK_VERTEX_INPUT_RATE_VERTEX ;

	//for normal
	vkVertexInputBindingDescription_array[1].binding = 1;
	vkVertexInputBindingDescription_array[1].stride = sizeof(float) * 3;//Vertex normal madhla kiti ne jump karaicha 
	vkVertexInputBindingDescription_array[1].inputRate = VK_VERTEX_INPUT_RATE_VERTEX ;

	//for texture
	vkVertexInputBindingDescription_array[2].binding = 2;
	vkVertexInputBindingDescription_array[2].stride = sizeof(float) * 2;//Vertex normal madhla kiti ne jump karaicha 
	vkVertexInputBindingDescription_array[2].inputRate = VK_VERTEX_INPUT_RATE_VERTEX ;

	//VkVertexInputAttributeDescription --> FOR SHADER MADHLE ATTRIBUTES
	VkVertexInputAttributeDescription vkVertexInputAttributeDescription_array[3];
	memset((void *) vkVertexInputAttributeDescription_array,0,sizeof(VkVertexInputAttributeDescription)* _ARRAYSIZE(vkVertexInputAttributeDescription_array));
	
	//for position
	vkVertexInputAttributeDescription_array[0].binding = 0;
	vkVertexInputAttributeDescription_array[0].location = 0;//for understanding, conceptually shader madhla location=0 so ha location 0 
	//should be same here and shader.
	vkVertexInputAttributeDescription_array[0].format = VK_FORMAT_R32G32B32_SFLOAT;
	vkVertexInputAttributeDescription_array[0].offset = 0;//how much to jump in attaribute of layout, more in interleaved.

	//for normal
	vkVertexInputAttributeDescription_array[1].binding = 1;
	vkVertexInputAttributeDescription_array[1].location = 1;//for understanding, conceptually shader madhla location=0 so ha location 0 
	//should be same here and shader.
	vkVertexInputAttributeDescription_array[1].format = VK_FORMAT_R32G32B32_SFLOAT;
	vkVertexInputAttributeDescription_array[1].offset = 0;//how much to jump in attaribute of layout, more in interleaved.

	//for texcoords
	vkVertexInputAttributeDescription_array[2].binding = 2;
	vkVertexInputAttributeDescription_array[2].location = 2;
	//should be same here and shader.
	vkVertexInputAttributeDescription_array[2].format = VK_FORMAT_R32G32_SFLOAT;
	vkVertexInputAttributeDescription_array[2].offset = 0;//how much to jump in attaribute of layout, more in interleaved.



	// PIPELINE STATE OBJECT (PSO) 1 :
	VkPipelineVertexInputStateCreateInfo vkPipelineVertexInputStateCreateInfo;
	memset((void *)&vkPipelineVertexInputStateCreateInfo,0,sizeof(VkPipelineVertexInputStateCreateInfo));

	vkPipelineVertexInputStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
	vkPipelineVertexInputStateCreateInfo.pNext = NULL;
	vkPipelineVertexInputStateCreateInfo.flags = 0 ;
	vkPipelineVertexInputStateCreateInfo.vertexBindingDescriptionCount = _ARRAYSIZE(vkVertexInputBindingDescription_array);
	vkPipelineVertexInputStateCreateInfo.pVertexBindingDescriptions = vkVertexInputBindingDescription_array ;
	vkPipelineVertexInputStateCreateInfo.vertexAttributeDescriptionCount = _ARRAYSIZE(vkVertexInputAttributeDescription_array);
	vkPipelineVertexInputStateCreateInfo.pVertexAttributeDescriptions = vkVertexInputAttributeDescription_array ;



	//Step 2 : INPUT ASSEMBLY STATE 

	VkPipelineInputAssemblyStateCreateInfo vkPipelineInputAssemblyStateCreateInfo;
	memset((void *)&vkPipelineInputAssemblyStateCreateInfo,0,sizeof(VkPipelineInputAssemblyStateCreateInfo));

	vkPipelineInputAssemblyStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO ;
	vkPipelineInputAssemblyStateCreateInfo.pNext = NULL;
	vkPipelineInputAssemblyStateCreateInfo.flags = 0;
	vkPipelineInputAssemblyStateCreateInfo.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST; // total 11 topology (https://registry.khronos.org/vulkan/specs/latest/man/html/VkPrimitiveTopology.html)
	//primitiveRestartEnable is one more member in this structure

	//Step 3 : RASTERIZER STATE

	VkPipelineRasterizationStateCreateInfo vkPipelineRasterizationStateCreateInfo;
	memset((void *)&vkPipelineRasterizationStateCreateInfo,0,sizeof(VkPipelineRasterizationStateCreateInfo));

	vkPipelineRasterizationStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO ;
	vkPipelineRasterizationStateCreateInfo.pNext = NULL;
	vkPipelineRasterizationStateCreateInfo.flags = 0;
	vkPipelineRasterizationStateCreateInfo.polygonMode = VK_POLYGON_MODE_FILL ;
	vkPipelineRasterizationStateCreateInfo.cullMode = VK_CULL_MODE_NONE ; 
	// both front face and back face culling can be given by using |, it saves rasterization efforts when we draw point or line, which doesn't have face
	vkPipelineRasterizationStateCreateInfo.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE ;
	vkPipelineRasterizationStateCreateInfo.lineWidth = 1.0;
	//depthBias and depthclamp is not required, but it is part of structure.
	
	//Step 4 : COLOR BLEND STAGE 

	VkPipelineColorBlendAttachmentState vkPipelineColorBlendAttachmentState_array[1];
	memset((void *)vkPipelineColorBlendAttachmentState_array,0,sizeof(VkPipelineColorBlendAttachmentState) * _ARRAYSIZE(vkPipelineColorBlendAttachmentState_array));

	vkPipelineColorBlendAttachmentState_array[0].colorWriteMask = 0xf; 
	//or we can give like --> VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT 
	//0x00000001 + 0x00000002 + 0x00000004 + 0x00000008 ==> 0x0000000f
	vkPipelineColorBlendAttachmentState_array[0].blendEnable = VK_FALSE;
	//more 7 members
	
	VkPipelineColorBlendStateCreateInfo vkPipelineColorBlendStateCreateInfo;
	memset((void *)&vkPipelineColorBlendStateCreateInfo,0,sizeof(VkPipelineColorBlendStateCreateInfo));

	vkPipelineColorBlendStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO ;
	vkPipelineColorBlendStateCreateInfo.pNext = NULL ;
	vkPipelineColorBlendStateCreateInfo.flags = 0;
	vkPipelineColorBlendStateCreateInfo.attachmentCount = _ARRAYSIZE(vkPipelineColorBlendAttachmentState_array);
	vkPipelineColorBlendStateCreateInfo.pAttachments = vkPipelineColorBlendAttachmentState_array;


	//Step 5 : VIEWPORT SCISSOR STATE.

	VkPipelineViewportStateCreateInfo vkPipelineViewportStateCreateInfo;
	memset((void *)&vkPipelineViewportStateCreateInfo,0,sizeof(VkPipelineViewportStateCreateInfo));

	vkPipelineViewportStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO ;
	vkPipelineViewportStateCreateInfo.pNext = NULL;
	vkPipelineViewportStateCreateInfo.flags = 0;
	vkPipelineViewportStateCreateInfo.viewportCount = 1; //that means we can specify multiple viewport as an array ...
	
	memset((void *)&vkViewport,0,sizeof(VkViewport));
	vkViewport.x = 0;
	vkViewport.y = 0;
	vkViewport.width = (float) vkExtent2D_swapchain.width;
	vkViewport.height = (float) vkExtent2D_swapchain.height;
	vkViewport.minDepth = 0.0f;
	vkViewport.maxDepth = 1.0f;

	vkPipelineViewportStateCreateInfo.pViewports = &vkViewport;
	vkPipelineViewportStateCreateInfo.scissorCount = 1;

	memset((void *) &vkRect2D_scissor, 0,sizeof(VkRect2D));
	vkRect2D_scissor.offset.x = 0;
	vkRect2D_scissor.offset.y = 0;
	vkRect2D_scissor.extent.width = vkExtent2D_swapchain.width;
	vkRect2D_scissor.extent.height = vkExtent2D_swapchain.height;

	vkPipelineViewportStateCreateInfo.pScissors = &vkRect2D_scissor;
	//Important Point :- VkCreateGraphicsPipelines is used to create muliple pipelines,so viewport count and scissor count members of his structure must be same.

	//Step 6 : DEPTH STATE.
	VkPipelineDepthStencilStateCreateInfo vkPipelineDepthStencilStateCreateInfo;
	memset((void *) &vkPipelineDepthStencilStateCreateInfo,0,sizeof(VkPipelineDepthStencilStateCreateInfo) );

	vkPipelineDepthStencilStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
	vkPipelineDepthStencilStateCreateInfo.depthTestEnable = VK_TRUE;
	vkPipelineDepthStencilStateCreateInfo.depthWriteEnable = VK_TRUE;
	vkPipelineDepthStencilStateCreateInfo.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
	vkPipelineDepthStencilStateCreateInfo.depthBoundsTestEnable = VK_FALSE;
	vkPipelineDepthStencilStateCreateInfo.back.failOp = VK_STENCIL_OP_KEEP;
	vkPipelineDepthStencilStateCreateInfo.back.passOp = VK_STENCIL_OP_KEEP;
	vkPipelineDepthStencilStateCreateInfo.back.compareOp = VK_COMPARE_OP_ALWAYS; //per pixel operation
	vkPipelineDepthStencilStateCreateInfo.stencilTestEnable = VK_FALSE;
	vkPipelineDepthStencilStateCreateInfo.front = vkPipelineDepthStencilStateCreateInfo.back;

	//Step 7 : DYNAMIC STATE     
	//Dynamic state is that PSO which you can change dynamically without specifying them statically while creating pipeline.
	//1. ViewPort -> //Command Buffer madhe we can do vkCmd to create dynamically
	//2. Scissor
	//3. Line width
	//4. Depth Bias
	//5. Blend Constants
	//6. Stencil Masks
	//7. Line width
	//etc......

	//We dont have any dynamic state.

	//Step 8 : MULTI SAMPLING STATE / MULTI SAMPLE STATE 
	//as in redbook its null because they have not used fragment shader, we have 
	VkPipelineMultisampleStateCreateInfo vkPipelineMultisampleStateCreateInfo;
	memset((void *)&vkPipelineMultisampleStateCreateInfo,0,sizeof(VkPipelineMultisampleStateCreateInfo));

	vkPipelineMultisampleStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO ;
	vkPipelineMultisampleStateCreateInfo.pNext = NULL;
	vkPipelineMultisampleStateCreateInfo.flags = 0;
	vkPipelineMultisampleStateCreateInfo.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT; //if this not specified validation error we get.
	//other members there but we are not using it.


	//Step 9 : SHADER STATE 
	//We have to make array only, as we have at least 2 shaders vertex shader and fragment shader, or 5 if i use? :)

	VkPipelineShaderStageCreateInfo vkPipelineShaderStageCreateInfo_array[2];
	memset((void *)vkPipelineShaderStageCreateInfo_array,0,sizeof(VkPipelineShaderStageCreateInfo) * _ARRAYSIZE(vkPipelineShaderStageCreateInfo_array));

	//vertex shader
	vkPipelineShaderStageCreateInfo_array[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO ;
	vkPipelineShaderStageCreateInfo_array[0].pNext = NULL; //if not given this for this particular step , gives validation error.
	//Sir found in Intel tutorial, those structure which have extension, for that pNext = NULL is must , if not gives validation error.
	vkPipelineShaderStageCreateInfo_array[0].flags = 0;
	vkPipelineShaderStageCreateInfo_array[0].stage = VK_SHADER_STAGE_VERTEX_BIT ;
	vkPipelineShaderStageCreateInfo_array[0].module = vkShaderModule_vertex_shader;
	vkPipelineShaderStageCreateInfo_array[0].pName = "main";
	vkPipelineShaderStageCreateInfo_array[0].pSpecializationInfo = NULL; //Important ahe so NULL dila...
	//As we are evolving, shader compilation is giving more functionalities, if any constant in shader, it will precompiled in SPIR-V like inline compile
	//Specialied shader--> specialization constant--> VkSpecializationInfo, we can give , (D3Dcompile Sir told already, (go read and repeat :))

	//framgment shader
	vkPipelineShaderStageCreateInfo_array[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO ;
	vkPipelineShaderStageCreateInfo_array[1].pNext = NULL; //if not given this for this particular step , gives validation error.
	//Sir found in Intel tutorial, those structure which have extension, for that pNext = NULL is must , if not gives validation error.
	vkPipelineShaderStageCreateInfo_array[1].flags = 0;
	vkPipelineShaderStageCreateInfo_array[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT  ;
	vkPipelineShaderStageCreateInfo_array[1].module = vkShaderModule_fragment_shader;
	vkPipelineShaderStageCreateInfo_array[1].pName = "main";
	vkPipelineShaderStageCreateInfo_array[1].pSpecializationInfo = NULL; //Important ahe so NULL dila...

	//Step 10 :TESSELLATOR STATE
	//We dot have tessellation shaders so we can omit this state

	//As pipelines are created from pipelines cache, now we will create PipelineCacheObject.

	VkPipelineCacheCreateInfo vkPipelineCacheCreateInfo;
	memset((void *)&vkPipelineCacheCreateInfo,0,sizeof(VkPipelineCacheCreateInfo));

	vkPipelineCacheCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO;
	vkPipelineCacheCreateInfo.pNext = NULL;
	vkPipelineCacheCreateInfo.flags = 0;

	VkPipelineCache vkPipelineCache = VK_NULL_HANDLE;

	vkResult = vkCreatePipelineCache(vkDevice,&vkPipelineCacheCreateInfo,NULL,&vkPipelineCache);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createPipeline():-Call to VkCreatePipelineCache() is failed (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createPipeline():-Call to VkCreatePipelineCache() succeeded \n");
	}

	//Create the actual graphics pipeline.
	VkGraphicsPipelineCreateInfo vkGraphicsPipelineCreateInfo;
	memset((void *)&vkGraphicsPipelineCreateInfo,0,sizeof(VkGraphicsPipelineCreateInfo));

	vkGraphicsPipelineCreateInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO ;
	vkGraphicsPipelineCreateInfo.pNext = NULL;
	vkGraphicsPipelineCreateInfo.flags = 0;
	vkGraphicsPipelineCreateInfo.pVertexInputState = &vkPipelineVertexInputStateCreateInfo;
	vkGraphicsPipelineCreateInfo.pInputAssemblyState = &vkPipelineInputAssemblyStateCreateInfo;
	vkGraphicsPipelineCreateInfo.pRasterizationState = &vkPipelineRasterizationStateCreateInfo;
	vkGraphicsPipelineCreateInfo.pColorBlendState = &vkPipelineColorBlendStateCreateInfo;
	vkGraphicsPipelineCreateInfo.pViewportState = &vkPipelineViewportStateCreateInfo;
	vkGraphicsPipelineCreateInfo.pDepthStencilState = &vkPipelineDepthStencilStateCreateInfo;
	vkGraphicsPipelineCreateInfo.pDynamicState = NULL;
	vkGraphicsPipelineCreateInfo.pMultisampleState = &vkPipelineMultisampleStateCreateInfo;
	vkGraphicsPipelineCreateInfo.stageCount = _ARRAYSIZE(vkPipelineShaderStageCreateInfo_array);
	vkGraphicsPipelineCreateInfo.pStages = vkPipelineShaderStageCreateInfo_array;
	vkGraphicsPipelineCreateInfo.pTessellationState = NULL;
	vkGraphicsPipelineCreateInfo.layout = vkPipelineLayout;
	vkGraphicsPipelineCreateInfo.renderPass = vkRenderPass;
	vkGraphicsPipelineCreateInfo.subpass = 0;
	vkGraphicsPipelineCreateInfo.basePipelineHandle = VK_NULL_HANDLE; //base pipeline theun vapraicha asel tr, we use, but currently we are not using it.
	vkGraphicsPipelineCreateInfo.basePipelineIndex = 0 ;


	vkResult = vkCreateGraphicsPipelines(vkDevice,vkPipelineCache,1,&vkGraphicsPipelineCreateInfo,NULL,&vkPipeline);//if we want to create vkGraphicsPipelineCreateInfo in array, but for now only 1.
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createPipeline():-Call to vkCreateGraphicsPipelines() is failed (%d)\n",vkResult);
		
			vkDestroyPipelineCache(vkDevice,vkPipelineCache,NULL);
			vkPipelineCache = VK_NULL_HANDLE;
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createPipeline():-Call to vkCreateGraphicsPipelines() succeeded \n");
	}

	//done with pipeline cache so destroy it
	vkDestroyPipelineCache(vkDevice,vkPipelineCache,NULL);
	vkPipelineCache = VK_NULL_HANDLE;
	

	return vkResult;
}

VkResult createFrameBuffers(void)
{
	VkResult vkResult = VK_SUCCESS;

	//Step 1: Declare VkImageView array

	//Step 3:-Do malloc for VkFrameBuffer
	vkFrameBuffer_array = (VkFramebuffer *) malloc (sizeof(VkFramebuffer) * swapChainImageCount);
	//error checking..


	for (uint32_t i = 0;i < swapChainImageCount ; i++)
	{
		////__start__ (to adjust with the code of depth) this is 2 of the 2 changes which are not specifically for depth but are recommended not part of depth though.
		VkImageView vkImageView_attachments_array[2];//depth added so its 2
		memset((void *)vkImageView_attachments_array,0,sizeof(VkImageView) * _ARRAYSIZE(vkImageView_attachments_array));

		VkFramebufferCreateInfo vkFramebufferCreateInfo;
		memset((void *)&vkFramebufferCreateInfo,0,sizeof(VkFramebufferCreateInfo));

		vkFramebufferCreateInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
		vkFramebufferCreateInfo.pNext = NULL;
		vkFramebufferCreateInfo.flags = 0;
		vkFramebufferCreateInfo.renderPass = vkRenderPass;
		vkFramebufferCreateInfo.attachmentCount = _ARRAYSIZE(vkImageView_attachments_array);
		vkFramebufferCreateInfo.pAttachments = vkImageView_attachments_array;
		vkFramebufferCreateInfo.width = vkExtent2D_swapchain.width;//minimum 4k, 16k supports for desktop
		vkFramebufferCreateInfo.height = vkExtent2D_swapchain.height;//minimum 4k, 16k supports for desktop
		vkFramebufferCreateInfo.layers = 1; //2048 layers //USECASE 2 to comment this line
		////__end__ (to adjust with the code of depth) this is 2 of the 2 changes which are not specifically for depth but are recommended not part of depth though.


		vkImageView_attachments_array [0] = swapChainImageViews_array[i];
		vkImageView_attachments_array [1] = vkImageView_depth;
		vkResult = vkCreateFramebuffer(vkDevice,&vkFramebufferCreateInfo,NULL,&vkFrameBuffer_array[i]);
		if (VK_SUCCESS != vkResult)
		{
			fprintf(gpFile, "createRenderPass():-Call to vkCreateFrameBuffer() is failed (%d)\n",vkResult);
			return vkResult;
		}
		else
		{
			fprintf(gpFile, "createRenderPass():-Call to vkCreateFrameBuffer() succeeded \n");
		}

	}

	return vkResult;
}


VkResult createSemaphores(void)
{

	//by default if no type specified, default semaphore is binary semaphore.
	VkResult vkResult = VK_SUCCESS;

	VkSemaphoreCreateInfo vkSemaphoreCreateInfo;
	memset((void *)&vkSemaphoreCreateInfo,0,sizeof(VkSemaphoreCreateInfo));

	vkSemaphoreCreateInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
	vkSemaphoreCreateInfo.pNext = NULL;
	vkSemaphoreCreateInfo.flags = 0; //must be zero, reserved.

	vkResult = vkCreateSemaphore(vkDevice,&vkSemaphoreCreateInfo,NULL,&vkSemaphore_backbuffer);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createSemaphores():-Call to vkCreateSemaphore() of back buffer is failed (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createSemaphores():-Call to vkCreateSemaphore() of back buffer succeeded \n");
	}


	vkResult = vkCreateSemaphore(vkDevice,&vkSemaphoreCreateInfo,NULL,&vkSemaphore_rendercomplete);
	if (VK_SUCCESS != vkResult)
	{
		fprintf(gpFile, "createSemaphores():-Call to vkCreateSemaphore() of render complete is failed (%d)\n",vkResult);
		return vkResult;
	}
	else
	{
		fprintf(gpFile, "createSemaphores():-Call to vkCreateSemaphore() of render complete succeeded \n");
	}

	return vkResult;
}


VkResult createFences(void)
{
	VkResult vkResult = VK_SUCCESS;

	VkFenceCreateInfo vkFenceCreateInfo;
	memset((void *)&vkFenceCreateInfo,0,sizeof(VkFenceCreateInfo));

	vkFenceCreateInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
	vkFenceCreateInfo.pNext = NULL;
	vkFenceCreateInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT; //0 if signaled, if VK_FENCE_CREATE_SIGNALED_BIT then unsignaled.

	vkFence_array =  (VkFence*)malloc(sizeof(VkFence)*swapChainImageCount);
	//do malloc error checking.

	for(uint32_t i = 0; i < swapChainImageCount;i++)
	{
		vkResult = vkCreateFence(vkDevice,&vkFenceCreateInfo,NULL,&vkFence_array[i]);
		if (VK_SUCCESS != vkResult)
		{
			fprintf(gpFile, "createFences():-Call to vkCreateFence() is failed (%d) at index %d\n",vkResult, i);
			return vkResult;
		}
		else
		{
			fprintf(gpFile, "createFences():-Call to vkCreateFence() succeeded at index %d\n",i);
		}
	}

	return vkResult;

}

VkResult buildCommandBuffers(void)
{
	VkResult vkResult = VK_SUCCESS;

	//Loop per swap chain image.

	for( uint32_t i = 0 ; i < swapChainImageCount; i++)
	{
		//reset command Buffers
		vkResult = vkResetCommandBuffer(vkCommandBuffer_array[i],0);// 0 specifies , this command buffer are prepared from command pool.
		//dont release the resourses created by commnad pool for this command buffers.
		//if want to release then use VK_COMMAND_BUFFER_RESET_RELEASE_RESOURCES_BIT 
		if (VK_SUCCESS != vkResult)
		{
			fprintf(gpFile, "buildCommandBuffers():-Call to vkResetCommandBuffer() is failed (%d) at index %d\n",vkResult, i);
			return vkResult;
		}
		else
		{
			fprintf(gpFile, "buildCommandBuffers():-Call to vkResetCommandBuffer() succeeded at index %d\n",i);
		}

		VkCommandBufferBeginInfo vkCommandBufferBeginInfo;
		memset((void *)&vkCommandBufferBeginInfo,0,sizeof(VkCommandBufferBeginInfo));

		vkCommandBufferBeginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
		vkCommandBufferBeginInfo.pNext = NULL;
		vkCommandBufferBeginInfo.flags = 0; // 0 indiacte 2 meanings , first, we will use only primarycommand buffer, second, we are not going to use this simultaneously between multiple threads.

		vkResult = vkBeginCommandBuffer(vkCommandBuffer_array[i],&vkCommandBufferBeginInfo);
		if (VK_SUCCESS != vkResult)
		{
			fprintf(gpFile, "buildCommandBuffers():-Call to vkBeginCommandBuffer() is failed (%d) at index %d\n",vkResult, i);
			return vkResult;
		}
		else
		{
			fprintf(gpFile, "buildCommandBuffers():-Call to vkBeginCommandBuffer() succeeded at index %d\n",i);
		}

		//Set clear values
		VkClearValue vkClearValue_array[2];

		memset((void *)vkClearValue_array,0,sizeof(VkClearValue)*_ARRAYSIZE(vkClearValue_array));


		vkClearValue_array[0].color = vkClearColorValue;
		vkClearValue_array[1].depthStencil = vkClearDepthStencilValue;


		//Render pass begin info
		VkRenderPassBeginInfo vkRenderPassBeginInfo ;

		memset((void *)&vkRenderPassBeginInfo,0,sizeof(VkRenderPassBeginInfo));

		vkRenderPassBeginInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
		vkRenderPassBeginInfo.pNext = NULL;
		vkRenderPassBeginInfo.renderPass = vkRenderPass;
		vkRenderPassBeginInfo.renderArea.offset.x = 0;	
		vkRenderPassBeginInfo.renderArea.offset.y = 0;
		vkRenderPassBeginInfo.renderArea.extent.width = vkExtent2D_swapchain.width; //analogous to d3dviewport or glviewport
		vkRenderPassBeginInfo.renderArea.extent.height = vkExtent2D_swapchain.height; //analogous to d3dviewport or glviewport
		vkRenderPassBeginInfo.clearValueCount = _ARRAYSIZE(vkClearValue_array);
		vkRenderPassBeginInfo.pClearValues = vkClearValue_array;
		vkRenderPassBeginInfo.framebuffer =  vkFrameBuffer_array[i];

		vkCmdBeginRenderPass(vkCommandBuffer_array[i],&vkRenderPassBeginInfo,VK_SUBPASS_CONTENTS_INLINE);

		//Bind with the pipeline
		vkCmdBindPipeline(vkCommandBuffer_array[i],VK_PIPELINE_BIND_POINT_GRAPHICS,vkPipeline);

		//Bind our descriptor set to the pipeline
		vkCmdBindDescriptorSets(vkCommandBuffer_array[i],VK_PIPELINE_BIND_POINT_GRAPHICS ,vkPipelineLayout,0,1,&vkDescriptorSet,0,NULL);

		//Bind with the vertex position buffer
		VkDeviceSize vkDeviceSize_offset_position[1];
		memset((void *)vkDeviceSize_offset_position,0,sizeof(VkDeviceSize)*_ARRAYSIZE(vkDeviceSize_offset_position));

		vkCmdBindVertexBuffers(vkCommandBuffer_array[i],0,1,&vertexData_position.vkBuffer,vkDeviceSize_offset_position);
		//VK_PIPELINE_BIND_POINT_GRAPHICS (second point)

		VkDeviceSize vkDeviceSize_offset_normal[1];
		memset((void *)vkDeviceSize_offset_normal,0,sizeof(VkDeviceSize)*_ARRAYSIZE(vkDeviceSize_offset_normal));

		vkCmdBindVertexBuffers(vkCommandBuffer_array[i],1,1,&vertexData_normal.vkBuffer,vkDeviceSize_offset_normal);

		//here we should call vulkan drawing functions
		// vkCmdDraw(vkCommandBuffer_array[i],36,1,0,0);

		//Bind with the texture buffer
		VkDeviceSize vkDeviceSize_offset_texcoord[1];
		memset((void *)vkDeviceSize_offset_texcoord,0,sizeof(VkDeviceSize)*_ARRAYSIZE(vkDeviceSize_offset_texcoord));

		vkCmdBindVertexBuffers(vkCommandBuffer_array[i],2,1,&vertexData_texcoord.vkBuffer,vkDeviceSize_offset_texcoord);

		vkCmdDraw(vkCommandBuffer_array[i], static_cast<uint32_t>(vertices_mandir.size()) ,1,0,0);

		vkCmdEndRenderPass(vkCommandBuffer_array[i]);

		//end command buffer recording
		vkResult = vkEndCommandBuffer(vkCommandBuffer_array[i]);
		if (VK_SUCCESS != vkResult)
		{
			fprintf(gpFile, "buildCommandBuffers():-Call to vkEndCommandBuffer() is failed (%d) at index %d\n",vkResult, i);
			return vkResult;
		}
		else
		{
			fprintf(gpFile, "buildCommandBuffers():-Call to vkEndCommandBuffer() succeeded at index %d\n",i);
		}
	}



	return vkResult;
}

VKAPI_ATTR VkBool32 VKAPI_CALL debugReportCallback(VkDebugReportFlagsEXT vkDebugReportFlagsEXT,
													VkDebugReportObjectTypeEXT vkDebugReportObjectTypeEXT,
													uint64_t object,
													size_t location,
													int32_t messageCode,
													const char * pLayerPrefix,
													const char * pMessage,
													void * pUserData)
{

	//Code
	fprintf(gpFile, "SSK_VALIDATION: debugReportCallback():- %s (%d) = %s \n",pLayerPrefix,messageCode,pMessage);

	return VK_FALSE;
}


bool loadObjFile(const char *path, std::vector<glm::vec3> & out_vertices, std::vector<glm::vec2> &out_uvs, std::vector<glm::vec3> &out_normals)
{
	std::vector< glm::vec3 > temp_vertices;
	std::vector< glm::vec2 > temp_uvs;
	std::vector< glm::vec3 > temp_normals;

	std::vector< unsigned int > vertexIndices, uvIndices, normalIndices;

	fprintf(gpFile, "In loadObjFile() \n");
	FILE *lpFile = fopen(path, "r");
	if(lpFile == NULL)
	{
		fprintf(gpFile, "File cannot be opened!!!\n");
		fclose(lpFile);
		fclose(gpFile);
		return false;
	}

	while(1)
	{
		char lineHeader[128];
		int res = fscanf(lpFile, "%s", lineHeader);
		
		if(res == EOF)
		{
			fprintf(gpFile, "EOF Occured!!!\n");
			break;
		}
		else if(strcmp(lineHeader, "v") == 0)
		{
			glm::vec3 vertex;
			fscanf(lpFile, "%f %f %f\n",&vertex[0],&vertex[1],&vertex[2] );
		//	fprintf(gpFile, "%f %f %f\n",vertex[0],vertex[1],vertex[2]);
			temp_vertices.push_back(vertex);			
		}
		else if(strcmp(lineHeader, "vt") == 0)
		{
			glm::vec2 uv;
			fscanf(lpFile, "%f %f\n", &uv[0],&uv[1]);
		//	fprintf(gpFile, "%f %f\n",uv[0],uv[1]);
			temp_uvs.push_back(uv);						
		}
		else if(strcmp(lineHeader, "vn") == 0)
		{
			glm::vec3 normal;
			fscanf(lpFile, "%f %f %f\n", &normal[0],&normal[1],&normal[2]);
		//	fprintf(gpFile, "%f %f %f\n",normal[0],normal[1],normal[2]);
			temp_normals.push_back(normal);			
		}
		else if(strcmp(lineHeader, "f") == 0)
		{
			unsigned int vertexIndex[3], uvIndex[3], normalIndex[3];
			int matches = fscanf(lpFile, "%d/%d/%d %d/%d/%d %d/%d/%d\n", &vertexIndex[0], &uvIndex[0], &normalIndex[0], &vertexIndex[1], &uvIndex[1], &normalIndex[1], &vertexIndex[2], &uvIndex[2], &normalIndex[2] );
			if (matches != 9)
			{
				fprintf(gpFile,"File can't be read by our simple parser :-( Try exporting with other options )\n");
				fclose(gpFile);
				return false;
			}
			vertexIndices.push_back(vertexIndex[0]);
			vertexIndices.push_back(vertexIndex[1]);
			vertexIndices.push_back(vertexIndex[2]);
			uvIndices    .push_back(uvIndex[0]);
			uvIndices    .push_back(uvIndex[1]);
			uvIndices    .push_back(uvIndex[2]);
			normalIndices.push_back(normalIndex[0]);
			normalIndices.push_back(normalIndex[1]);
			normalIndices.push_back(normalIndex[2]);
	//		fprintf(gpFile, "%d/%d/%d %d/%d/%d %d/%d/%d\n", vertexIndex[0], uvIndex[0], normalIndex[0], vertexIndex[1], uvIndex[1], normalIndex[1], vertexIndex[2], uvIndex[2], normalIndex[2] );
		}
		else
		{
		//	fprintf(gpFile, "Last ELse !!!\n");
		}
	}

	for( unsigned int i=0; i<vertexIndices.size(); i++ )
	{
		unsigned int vertexIndex = vertexIndices[i];
		glm::vec3 vertex = temp_vertices[ vertexIndex-1 ];			
		out_vertices.push_back(vertex);		
	}

	for( unsigned int i=0; i<uvIndices.size(); i++ )
	{
		unsigned int uvIndex = uvIndices[i];
		glm::vec2 uv = temp_uvs[ uvIndex-1 ];
		out_uvs.push_back(uv);
	}

	for( unsigned int i=0; i<normalIndices.size(); i++ )
	{
		unsigned int normalIndex = normalIndices[i];
		glm::vec3 normal = temp_normals[ normalIndex-1 ];
		out_normals.push_back(normal);
	}

	fclose(lpFile);
	return true;
}


bool loadGLTFFile(const char* path, std::vector<glm::vec3>& out_vertices,std::vector<glm::vec2>& out_uvs,std::vector<glm::vec3>& out_normals)
{
    cgltf_options options;
	memset((void *)&options,0,sizeof(cgltf_options));
    //cgltf_data* gltfData = NULL;//locally if we try, the code crashes because when it is referenced in createTexture()
	// the data is already freed so we get dangling, so the freeing part is moved after createTexture()

    cgltf_result result = cgltf_parse_file(&options, path, &gltfData);//parse the file
    if (cgltf_result_success!= result) 
	{
        fprintf(gpFile, "loadGLTFFile():-Failed to parse glTF/glb file: %s\n", path);
        return false;
    }

    result = cgltf_load_buffers(&options, gltfData, path);// Load buffers from embedded .bin
    if (cgltf_result_success != result) 
	{
        fprintf(gpFile, "loadGLTFFile():-Failed to load buffers: %s\n", path);
        cgltf_free(gltfData);
        return false;
    }

    out_vertices.clear();
    out_uvs.clear();
    out_normals.clear();

    
    for (size_t mi = 0; mi < gltfData->meshes_count; ++mi) // Traverse all meshes and primitives as per the meshes count in model
	{
        const cgltf_mesh* mesh = &gltfData->meshes[mi];

		fprintf(gpFile, "loadGLTFFile():- Mesh %zu has %zu primitives, vertices so far = %zu\n", mi, mesh->primitives_count, out_vertices.size());
		//loadGLTFFile():- Mesh 0 has 1 primitives, vertices so far = 0
		//loadGLTFFile():- Mesh 1 has 1 primitives, vertices so far = 9252
		//loadGLTFFile():- Mesh 2 has 1 primitives, vertices so far = 9390
		//9390-9252 = 138, base is 138 , we have to skip them..
		if (2==mi)
		{
			fprintf(gpFile, "loadGLTFFile():- Skipping the base mesh %zu ..the base.\n", mi);
			continue;
		}


        for (size_t pi = 0; pi < mesh->primitives_count; ++pi) 
	    {
            const cgltf_primitive* prim = &mesh->primitives[pi];

            const cgltf_accessor* cgltf_accessor_for_pos = NULL;
            const cgltf_accessor* cgltf_accessor_for_norm = NULL;
            const cgltf_accessor* cgltf_accessor_for_uv = NULL;

            
            for (size_t ai = 0; ai < prim->attributes_count; ++ai) // Finding the attributes as per the attributes count
			{
                const cgltf_attribute* attr = &prim->attributes[ai];
                if (attr->type == cgltf_attribute_type_position)
				{
					cgltf_accessor_for_pos = attr->data;
				}
                else if (attr->type == cgltf_attribute_type_normal)
				{
					cgltf_accessor_for_norm = attr->data;
				}
                else if (attr->type == cgltf_attribute_type_texcoord)
				{
					cgltf_accessor_for_uv = attr->data;
				}
            }

            
            for (size_t i = 0; i < prim->indices->count; ++i) // Expanding the indexed data as per the indices count
			{
                cgltf_uint idx = cgltf_accessor_read_index(prim->indices, i);

                glm::vec3 vertex = {0,0,0};
                if (cgltf_accessor_for_pos) 
				{
					cgltf_accessor_read_float(cgltf_accessor_for_pos, idx, &vertex.x, 3);
				}
                out_vertices.push_back(vertex);

                glm::vec3 normal = {0,0,0};
                if (cgltf_accessor_for_norm)
				{
					cgltf_accessor_read_float(cgltf_accessor_for_norm, idx, &normal.x, 3);
				}
                out_normals.push_back(normal);

                glm::vec2 tex = {0,0};
                if (cgltf_accessor_for_uv)
				{
					cgltf_accessor_read_float(cgltf_accessor_for_uv, idx, &tex.x, 2);
				}
                out_uvs.push_back(tex);
            }
			if (!glbModelTextureBytes && 
				prim->material && 
				prim->material->pbr_metallic_roughness.base_color_texture.texture &&
				prim->material->pbr_metallic_roughness.base_color_texture.texture->image &&
				prim->material->pbr_metallic_roughness.base_color_texture.texture->image->buffer_view)
			{
				const cgltf_buffer_view* bv = prim->material->pbr_metallic_roughness.base_color_texture.texture->image->buffer_view;
				glbModelTextureBytes = (const uint8_t*)bv->buffer->data + bv->offset;
				glbModelTextureSize = (int) bv->size;

				fprintf(gpFile,"loadGLTFFile():-Embedded texture in GLB model found and the size is %u bytes\n",glbModelTextureSize);
			}
        }
    }

    //cgltf_free(gltfData);//locally if we try, the code crashes because when it is referenced in createTexture()
	// the data is already freed so we get dangling, so the freeing part is moved after createTexture()
    fprintf(gpFile, "loadGLTFFile():-Loaded glTF/glb successfully: %s (vertices=%zu)\n", path, out_vertices.size());
    return true;
}

//Below funtions is made same like .obj model loading, it doesn't have materials texture in it.
// bool loadGLTFFile(const char* path, std::vector<glm::vec3>& out_vertices,std::vector<glm::vec2>& out_uvs,std::vector<glm::vec3>& out_normals)
// {
//     cgltf_options options = {0};
//     cgltf_data* data = NULL;
//     cgltf_result result = cgltf_parse_file(&options, path, &data);
//     if (result != cgltf_result_success) 
// 	{
//         fprintf(stderr, "Failed to parse glTF/glb file: %s\n", path);
//         return false;
//     }

//     // Load buffers from external or embedded .bin
//     result = cgltf_load_buffers(&options, data, path);
//     if (result != cgltf_result_success) 
// 	{
//         fprintf(stderr, "Failed to load buffers: %s\n", path);
//         cgltf_free(data);
//         return false;
//     }

//     out_vertices.clear();
//     out_uvs.clear();
//     out_normals.clear();

//     // Traverse all meshes and primitives
//     for (size_t mi = 0; mi < data->meshes_count; ++mi) 
// 	{
//         const cgltf_mesh* mesh = &data->meshes[mi];
//         for (size_t pi = 0; pi < mesh->primitives_count; ++pi) 
// 	    {
//             const cgltf_primitive* prim = &mesh->primitives[pi];

//             const cgltf_accessor* cgltf_accessor_for_pos = NULL;
//             const cgltf_accessor* cgltf_accessor_for_norm = NULL;
//             const cgltf_accessor* cgltf_accessor_for_uv = NULL;

//             // Find attributes
//             for (size_t ai = 0; ai < prim->attributes_count; ++ai) 
// 			{
//                 const cgltf_attribute* attr = &prim->attributes[ai];
//                 if (attr->type == cgltf_attribute_type_position)
// 				{
// 					cgltf_accessor_for_pos = attr->data;
// 				}
//                 else if (attr->type == cgltf_attribute_type_normal)
// 				{
// 					cgltf_accessor_for_norm = attr->data;
// 				}
//                 else if (attr->type == cgltf_attribute_type_texcoord)
// 				{
// 					cgltf_accessor_for_uv = attr->data;
// 				}
//             }

//             // Expand indexed data
//             for (size_t i = 0; i < prim->indices->count; ++i) 
// 			{
//                 cgltf_uint idx = cgltf_accessor_read_index(prim->indices, i);

//                 glm::vec3 vertex = {0,0,0};
//                 if (cgltf_accessor_for_pos) 
// 				{
// 					cgltf_accessor_read_float(cgltf_accessor_for_pos, idx, &vertex.x, 3);
// 				}
//                 out_vertices.push_back(vertex);

//                 glm::vec3 normal = {0,0,0};
//                 if (cgltf_accessor_for_norm)
// 				{
// 					cgltf_accessor_read_float(cgltf_accessor_for_norm, idx, &normal.x, 3);
// 				}
//                 out_normals.push_back(normal);

//                 glm::vec2 tex = {0,0};
//                 if (cgltf_accessor_for_uv)
// 				{
// 					cgltf_accessor_read_float(cgltf_accessor_for_uv, idx, &tex.x, 2);
// 				}
//                 out_uvs.push_back(tex);
//             }
//         }
//     }

//     cgltf_free(data);
//     fprintf(stdout, "Loaded glTF/glb successfully: %s (vertices=%zu)\n", path, out_vertices.size());
//     return true;
// }

