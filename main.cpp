#pragma once

#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>
#include <dxgi.h>
#include <unordered_map>
#include <atomic>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "dxgi.lib")

using namespace DirectX;

#ifdef _DEBUG
#define DX_CHECK(x) { HRESULT hr__ = (x); if(FAILED(hr__)) { __debugbreak(); } }
#define DX_ASSERT(x) if(!(x)) { __debugbreak(); }
#else
#define DX_CHECK(x) (x)
#define DX_ASSERT(x)
#endif

class RefCountedObject {
private:
    mutable std::atomic<long> m_refCount;
public:
    RefCountedObject() : m_refCount(1) {}
    virtual ~RefCountedObject() {}

    void AddRef() const {
        m_refCount.fetch_add(1, std::memory_order_relaxed);
    }

    void Release() const {
        if (m_refCount.fetch_sub(1, std::memory_order_acq_rel) == 1) {
            delete this;
        }
    }

    long GetRefCount() const {
        return m_refCount.load(std::memory_order_relaxed);
    }

    RefCountedObject(const RefCountedObject&) = delete;
    RefCountedObject& operator=(const RefCountedObject&) = delete;

    RefCountedObject(RefCountedObject&& other) noexcept : m_refCount(other.m_refCount.load()) {
        other.m_refCount = 0;
    }

    RefCountedObject& operator=(RefCountedObject&& other) noexcept {
        if (this != &other) {
            m_refCount = other.m_refCount.load();
            other.m_refCount = 0;
        }
        return *this;
    }
};

template<typename T>
class D3DRefCounted {
private:
    T* m_ptr;
public:
    D3DRefCounted(T* ptr = nullptr) : m_ptr(ptr) {
        if (m_ptr) m_ptr->AddRef();
    }

    ~D3DRefCounted() {
        if (m_ptr) m_ptr->Release();
    }

    D3DRefCounted(const D3DRefCounted& other) : m_ptr(other.m_ptr) {
        if (m_ptr) m_ptr->AddRef();
    }

    D3DRefCounted& operator=(const D3DRefCounted& other) {
        if (this != &other) {
            if (m_ptr) m_ptr->Release();
            m_ptr = other.m_ptr;
            if (m_ptr) m_ptr->AddRef();
        }
        return *this;
    }

    D3DRefCounted(D3DRefCounted&& other) noexcept : m_ptr(other.m_ptr) {
        other.m_ptr = nullptr;
    }

    D3DRefCounted& operator=(D3DRefCounted&& other) noexcept {
        if (this != &other) {
            if (m_ptr) m_ptr->Release();
            m_ptr = other.m_ptr;
            other.m_ptr = nullptr;
        }
        return *this;
    }

    T* Get() const { return m_ptr; }
    T* operator->() const { return m_ptr; }
    T** GetAddressOf() { return &m_ptr; }
    T* const* GetAddressOf() const { return &m_ptr; }

    bool IsValid() const { return m_ptr != nullptr; }

    void Reset(T* ptr = nullptr) {
        if (m_ptr) m_ptr->Release();
        m_ptr = ptr;
        if (m_ptr) m_ptr->AddRef();
    }

    T* Detach() {
        T* ptr = m_ptr;
        m_ptr = nullptr;
        return ptr;
    }

    operator bool() const { return m_ptr != nullptr; }
};

struct Vertex {
    XMFLOAT3 position;
    XMFLOAT4 color;
};

struct ConstantBuffer {
    XMMATRIX worldViewProj;
    XMFLOAT4 color;
    XMFLOAT4 debugInfo;
};

HWND g_hWnd = nullptr;

D3DRefCounted<ID3D11Device> g_device;
D3DRefCounted<ID3D11DeviceContext> g_context;
D3DRefCounted<IDXGISwapChain> g_swapChain;
D3DRefCounted<ID3D11RenderTargetView> g_renderTargetView;
D3DRefCounted<ID3D11DepthStencilView> g_depthStencilView;
D3DRefCounted<ID3D11Texture2D> g_depthStencilBuffer;

D3DRefCounted<ID3D11Buffer> g_vertexBuffer;
D3DRefCounted<ID3D11Buffer> g_indexBuffer;
D3DRefCounted<ID3D11Buffer> g_constantBuffer;
D3DRefCounted<ID3D11VertexShader> g_vertexShader;
D3DRefCounted<ID3D11PixelShader> g_pixelShader;
D3DRefCounted<ID3D11InputLayout> g_inputLayout;

D3DRefCounted<ID3D11DepthStencilState> g_dssWriteStencil;
D3DRefCounted<ID3D11DepthStencilState> g_dssDrawOutline;
D3DRefCounted<ID3D11DepthStencilState> g_dssNormal;
D3DRefCounted<ID3D11RasterizerState> g_rsSolid;
D3DRefCounted<ID3D11BlendState> g_bsOpaque;

float g_cameraYaw = 0.0f;
float g_cameraPitch = 0.0f;
float g_cameraDistance = 5.0f;
float g_targetCameraDistance = 5.0f;

float g_cubeRotationX = 0.0f;
float g_cubeRotationY = 0.0f;
float g_targetCubeRotationX = 0.0f;
float g_targetCubeRotationY = 0.0f;

bool g_rmbDown = false;
bool g_mmbDown = false;
bool g_showOutline = false;
POINT g_lastMousePos = { 0, 0 };
int g_windowWidth = 800;
int g_windowHeight = 600;

const float ROTATION_SPEED = 0.005f;
const float ZOOM_SPEED = 0.01f;
const float SMOOTHING_FACTOR = 10.0f;

Vertex g_cubeVertices[] = {
    {{-1.0f, -1.0f, -1.0f}, {1.0f, 0.0f, 0.0f, 1.0f}},
    {{-1.0f,  1.0f, -1.0f}, {0.0f, 1.0f, 0.0f, 1.0f}},
    {{ 1.0f,  1.0f, -1.0f}, {0.0f, 0.0f, 1.0f, 1.0f}},
    {{ 1.0f, -1.0f, -1.0f}, {1.0f, 1.0f, 0.0f, 1.0f}},
    {{-1.0f, -1.0f,  1.0f}, {1.0f, 0.0f, 1.0f, 1.0f}},
    {{-1.0f,  1.0f,  1.0f}, {0.0f, 1.0f, 1.0f, 1.0f}},
    {{ 1.0f,  1.0f,  1.0f}, {1.0f, 1.0f, 1.0f, 1.0f}},
    {{ 1.0f, -1.0f,  1.0f}, {0.5f, 0.5f, 0.5f, 1.0f}},
};

WORD g_cubeIndices[] = {
    0, 1, 2, 0, 2, 3,
    4, 6, 5, 4, 7, 6,
    1, 5, 6, 1, 6, 2,
    0, 4, 5, 0, 5, 1,
    0, 7, 4, 0, 3, 7,
    3, 2, 6, 3, 6, 7,
};

class DebugTracker {
private:
    static std::unordered_map<void*, size_t> s_allocations;
    static std::atomic<size_t> s_totalMemory;
public:
    static void TrackAllocation(void* ptr, size_t size) {
        s_allocations[ptr] = size;
        s_totalMemory.fetch_add(size);
    }

    static void TrackDeallocation(void* ptr) {
        auto it = s_allocations.find(ptr);
        if (it != s_allocations.end()) {
            s_totalMemory.fetch_sub(it->second);
            s_allocations.erase(it);
        }
    }

    static size_t GetTotalMemory() {
        return s_totalMemory.load();
    }

    static void CheckLeaks() {
        if (!s_allocations.empty()) {
            OutputDebugStringA("Memory leaks detected!\n");
            for (const auto& pair : s_allocations) {
                char buffer[256];
                sprintf_s(buffer, "Leak: %p, size: %zu\n", pair.first, pair.second);
                OutputDebugStringA(buffer);
            }
        }
    }
};

#ifdef _DEBUG
#define DEBUG_TRACK_ALLOC(ptr, size) DebugTracker::TrackAllocation(ptr, size)
#define DEBUG_TRACK_FREE(ptr) DebugTracker::TrackDeallocation(ptr)
#else
#define DEBUG_TRACK_ALLOC(ptr, size)
#define DEBUG_TRACK_FREE(ptr)
#endif

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
bool InitWindow(HINSTANCE hInstance, int nCmdShow);
bool InitDirect3D();
void InitPipeline();
void InitCube();
void InitStates();
void UpdateCamera(float deltaTime);
void UpdateCubeRotation(float deltaTime);
void Render();
void Cleanup();
void ResizeBuffers(int width, int height);
XMMATRIX GetAdjustedProjectionMatrix();

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    if (!InitWindow(hInstance, nCmdShow)) return 1;
    if (!InitDirect3D()) return 1;

    InitPipeline();
    InitCube();
    InitStates();

    MSG msg = { 0 };
    DWORD lastTime = GetTickCount();

    while (msg.message != WM_QUIT) {
        if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        else {
            DWORD currentTime = GetTickCount();
            float deltaTime = (currentTime - lastTime) / 1000.0f;
            lastTime = currentTime;

            if (deltaTime > 0.1f) deltaTime = 0.1f;

            UpdateCamera(deltaTime);
            UpdateCubeRotation(deltaTime);
            Render();
        }
    }

    Cleanup();
    return (int)msg.wParam;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_DESTROY:
        PostQuitMessage(0);
        break;

    case WM_LBUTTONDOWN:
        g_showOutline = !g_showOutline;
        SetCapture(hWnd);
        break;

    case WM_MBUTTONDOWN:
        g_mmbDown = true;
        GetCursorPos(&g_lastMousePos);
        SetCapture(hWnd);
        break;

    case WM_MBUTTONUP:
        g_mmbDown = false;
        ReleaseCapture();
        break;

    case WM_RBUTTONDOWN:
        g_rmbDown = true;
        GetCursorPos(&g_lastMousePos);
        SetCapture(hWnd);
        break;

    case WM_RBUTTONUP:
        g_rmbDown = false;
        ReleaseCapture();
        break;

    case WM_MOUSEWHEEL: {
        int delta = GET_WHEEL_DELTA_WPARAM(wParam);
        g_targetCameraDistance -= delta * ZOOM_SPEED;
        if (g_targetCameraDistance < 1.0f) g_targetCameraDistance = 1.0f;
        if (g_targetCameraDistance > 20.0f) g_targetCameraDistance = 20.0f;
        break;
    }

    case WM_SIZE:
        if (g_device.Get() && wParam != SIZE_MINIMIZED) {
            int width = LOWORD(lParam);
            int height = HIWORD(lParam);
            if (width > 0 && height > 0) ResizeBuffers(width, height);
        }
        break;

    case WM_MOUSEMOVE: {
        POINT currentPos;
        GetCursorPos(&currentPos);
        int dx = currentPos.x - g_lastMousePos.x;
        int dy = currentPos.y - g_lastMousePos.y;

        if (g_rmbDown) {
            g_targetCubeRotationY -= dx * ROTATION_SPEED;
            g_targetCubeRotationX += dy * ROTATION_SPEED;
        }
        else if (g_mmbDown) {
            g_targetCameraDistance += dy * ZOOM_SPEED;
            if (g_targetCameraDistance < 1.0f) g_targetCameraDistance = 1.0f;
            if (g_targetCameraDistance > 20.0f) g_targetCameraDistance = 20.0f;
        }

        g_lastMousePos = currentPos;
        break;
    }

    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) {
            PostQuitMessage(0);
        }
        else if (wParam == VK_ADD || wParam == VK_OEM_PLUS) {
            g_targetCameraDistance -= 1.0f;
            if (g_targetCameraDistance < 1.0f) g_targetCameraDistance = 1.0f;
        }
        else if (wParam == VK_SUBTRACT || wParam == VK_OEM_MINUS) {
            g_targetCameraDistance += 1.0f;
            if (g_targetCameraDistance > 20.0f) g_targetCameraDistance = 20.0f;
        }
        break;

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

bool InitWindow(HINSTANCE hInstance, int nCmdShow) {
    WNDCLASSEX wc = {};
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"DX11WindowClass";

    if (!RegisterClassEx(&wc)) return false;

    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);

    g_hWnd = CreateWindowEx(
        WS_EX_APPWINDOW,
        wc.lpszClassName,
        L"DirectX 11 Cube",
        WS_POPUP | WS_VISIBLE,
        0, 0,
        screenWidth, screenHeight,
        nullptr, nullptr, hInstance, nullptr);

    if (!g_hWnd) return false;

    ShowWindow(g_hWnd, SW_SHOWMAXIMIZED);
    UpdateWindow(g_hWnd);

    return true;
}

bool InitDirect3D() {
    RECT clientRect;
    GetClientRect(g_hWnd, &clientRect);
    g_windowWidth = clientRect.right - clientRect.left;
    g_windowHeight = clientRect.bottom - clientRect.top;

    DXGI_SWAP_CHAIN_DESC scd = {};
    scd.BufferCount = 1;
    scd.BufferDesc.Width = g_windowWidth;
    scd.BufferDesc.Height = g_windowHeight;
    scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    scd.BufferDesc.RefreshRate.Numerator = 60;
    scd.BufferDesc.RefreshRate.Denominator = 1;
    scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scd.OutputWindow = g_hWnd;
    scd.SampleDesc.Count = 1;
    scd.SampleDesc.Quality = 0;
    scd.Windowed = TRUE;

    D3D_FEATURE_LEVEL featureLevels[] = { D3D_FEATURE_LEVEL_11_0 };

    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    IDXGISwapChain* swapChain = nullptr;

    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr,
        D3D_DRIVER_TYPE_HARDWARE,
        nullptr,
        0,
        featureLevels,
        1,
        D3D11_SDK_VERSION,
        &scd,
        &swapChain,
        &device,
        nullptr,
        &context);

    if (FAILED(hr)) return false;

    g_device = D3DRefCounted<ID3D11Device>(device);
    g_context = D3DRefCounted<ID3D11DeviceContext>(context);
    g_swapChain = D3DRefCounted<IDXGISwapChain>(swapChain);

    ID3D11Texture2D* backBuffer = nullptr;
    hr = g_swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&backBuffer);
    if (FAILED(hr)) return false;

    ID3D11RenderTargetView* rtv = nullptr;
    hr = g_device->CreateRenderTargetView(backBuffer, nullptr, &rtv);
    backBuffer->Release();
    if (FAILED(hr)) return false;

    g_renderTargetView = D3DRefCounted<ID3D11RenderTargetView>(rtv);

    D3D11_TEXTURE2D_DESC depthDesc = {};
    depthDesc.Width = g_windowWidth;
    depthDesc.Height = g_windowHeight;
    depthDesc.MipLevels = 1;
    depthDesc.ArraySize = 1;
    depthDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    depthDesc.SampleDesc.Count = 1;
    depthDesc.SampleDesc.Quality = 0;
    depthDesc.Usage = D3D11_USAGE_DEFAULT;
    depthDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;

    ID3D11Texture2D* depthBuffer = nullptr;
    hr = g_device->CreateTexture2D(&depthDesc, nullptr, &depthBuffer);
    if (FAILED(hr)) return false;

    g_depthStencilBuffer = D3DRefCounted<ID3D11Texture2D>(depthBuffer);

    D3D11_DEPTH_STENCIL_VIEW_DESC dsvDesc = {};
    dsvDesc.Format = depthDesc.Format;
    dsvDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
    dsvDesc.Texture2D.MipSlice = 0;

    ID3D11DepthStencilView* dsv = nullptr;
    hr = g_device->CreateDepthStencilView(g_depthStencilBuffer.Get(), &dsvDesc, &dsv);
    if (FAILED(hr)) return false;

    g_depthStencilView = D3DRefCounted<ID3D11DepthStencilView>(dsv);

    g_context->OMSetRenderTargets(1, g_renderTargetView.GetAddressOf(), g_depthStencilView.Get());

    D3D11_VIEWPORT viewport = {};
    viewport.TopLeftX = 0;
    viewport.TopLeftY = 0;
    viewport.Width = (float)g_windowWidth;
    viewport.Height = (float)g_windowHeight;
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;
    g_context->RSSetViewports(1, &viewport);

    return true;
}

void ResizeBuffers(int width, int height) {
    if (!g_device.Get()) return;

    g_context->OMSetRenderTargets(0, nullptr, nullptr);

    g_renderTargetView = nullptr;
    g_depthStencilView = nullptr;
    g_depthStencilBuffer = nullptr;

    DX_CHECK(g_swapChain->ResizeBuffers(1, width, height, DXGI_FORMAT_R8G8B8A8_UNORM, 0));

    ID3D11Texture2D* backBuffer = nullptr;
    DX_CHECK(g_swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&backBuffer));

    ID3D11RenderTargetView* rtv = nullptr;
    DX_CHECK(g_device->CreateRenderTargetView(backBuffer, nullptr, &rtv));
    backBuffer->Release();

    g_renderTargetView = D3DRefCounted<ID3D11RenderTargetView>(rtv);

    D3D11_TEXTURE2D_DESC depthDesc = {};
    depthDesc.Width = width;
    depthDesc.Height = height;
    depthDesc.MipLevels = 1;
    depthDesc.ArraySize = 1;
    depthDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    depthDesc.SampleDesc.Count = 1;
    depthDesc.SampleDesc.Quality = 0;
    depthDesc.Usage = D3D11_USAGE_DEFAULT;
    depthDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;

    ID3D11Texture2D* depthBuffer = nullptr;
    DX_CHECK(g_device->CreateTexture2D(&depthDesc, nullptr, &depthBuffer));

    g_depthStencilBuffer = D3DRefCounted<ID3D11Texture2D>(depthBuffer);

    D3D11_DEPTH_STENCIL_VIEW_DESC dsvDesc = {};
    dsvDesc.Format = depthDesc.Format;
    dsvDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
    dsvDesc.Texture2D.MipSlice = 0;

    ID3D11DepthStencilView* dsv = nullptr;
    DX_CHECK(g_device->CreateDepthStencilView(g_depthStencilBuffer.Get(), &dsvDesc, &dsv));

    g_depthStencilView = D3DRefCounted<ID3D11DepthStencilView>(dsv);

    g_windowWidth = width;
    g_windowHeight = height;

    D3D11_VIEWPORT viewport = {};
    viewport.TopLeftX = 0;
    viewport.TopLeftY = 0;
    viewport.Width = (float)width;
    viewport.Height = (float)height;
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;
    g_context->RSSetViewports(1, &viewport);

    g_context->OMSetRenderTargets(1, g_renderTargetView.GetAddressOf(), g_depthStencilView.Get());
}

XMMATRIX GetAdjustedProjectionMatrix() {
    float aspectRatio = (float)g_windowWidth / (float)g_windowHeight;
    return XMMatrixPerspectiveFovLH(XM_PIDIV4, aspectRatio, 0.1f, 100.0f);
}

void InitPipeline() {
    const char* vsCode =
        "cbuffer ConstantBuffer : register(b0) { "
        "    matrix WorldViewProj; "
        "    float4 Color; "
        "    float4 DebugInfo; "
        "}; "
        "struct VS_IN { "
        "    float3 Pos : POSITION; "
        "    float4 Color : COLOR; "
        "}; "
        "struct VS_OUT { "
        "    float4 Pos : SV_POSITION; "
        "    float4 Color : COLOR; "
        "}; "
        "VS_OUT main(VS_IN input) { "
        "    VS_OUT output; "
        "    output.Pos = mul(float4(input.Pos, 1.0f), WorldViewProj); "
        "    output.Color = input.Color * Color; "
        "    return output; "
        "}";

    const char* psCode =
        "struct PS_IN { "
        "    float4 Pos : SV_POSITION; "
        "    float4 Color : COLOR; "
        "}; "
        "float4 main(PS_IN input) : SV_Target { "
        "    return input.Color; "
        "}";

    ID3DBlob* vsBlob = nullptr;
    ID3DBlob* psBlob = nullptr;
    ID3DBlob* errorBlob = nullptr;

    DX_CHECK(D3DCompile(vsCode, strlen(vsCode), nullptr, nullptr, nullptr,
        "main", "vs_5_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &vsBlob, &errorBlob));

    ID3D11VertexShader* vs = nullptr;
    DX_CHECK(g_device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(),
        nullptr, &vs));
    g_vertexShader = D3DRefCounted<ID3D11VertexShader>(vs);

    DX_CHECK(D3DCompile(psCode, strlen(psCode), nullptr, nullptr, nullptr,
        "main", "ps_5_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &psBlob, &errorBlob));

    ID3D11PixelShader* ps = nullptr;
    DX_CHECK(g_device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(),
        nullptr, &ps));
    g_pixelShader = D3DRefCounted<ID3D11PixelShader>(ps);

    D3D11_INPUT_ELEMENT_DESC layout[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 }
    };

    ID3D11InputLayout* inputLayout = nullptr;
    DX_CHECK(g_device->CreateInputLayout(layout, 2, vsBlob->GetBufferPointer(),
        vsBlob->GetBufferSize(), &inputLayout));

    g_inputLayout = D3DRefCounted<ID3D11InputLayout>(inputLayout);

    if (vsBlob) vsBlob->Release();
    if (psBlob) psBlob->Release();
    if (errorBlob) errorBlob->Release();

    D3D11_BUFFER_DESC cbDesc = {};
    cbDesc.ByteWidth = sizeof(ConstantBuffer);
    cbDesc.Usage = D3D11_USAGE_DYNAMIC;
    cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    cbDesc.MiscFlags = 0;
    cbDesc.StructureByteStride = 0;

    ID3D11Buffer* cb = nullptr;
    DX_CHECK(g_device->CreateBuffer(&cbDesc, nullptr, &cb));
    g_constantBuffer = D3DRefCounted<ID3D11Buffer>(cb);
}

void InitCube() {
    D3D11_BUFFER_DESC vbd = {};
    vbd.ByteWidth = sizeof(g_cubeVertices);
    vbd.Usage = D3D11_USAGE_IMMUTABLE;
    vbd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    vbd.CPUAccessFlags = 0;
    vbd.MiscFlags = 0;
    vbd.StructureByteStride = 0;

    D3D11_SUBRESOURCE_DATA vinit = {};
    vinit.pSysMem = g_cubeVertices;
    vinit.SysMemPitch = 0;
    vinit.SysMemSlicePitch = 0;

    ID3D11Buffer* vb = nullptr;
    DX_CHECK(g_device->CreateBuffer(&vbd, &vinit, &vb));
    g_vertexBuffer = D3DRefCounted<ID3D11Buffer>(vb);

    D3D11_BUFFER_DESC ibd = {};
    ibd.ByteWidth = sizeof(g_cubeIndices);
    ibd.Usage = D3D11_USAGE_IMMUTABLE;
    ibd.BindFlags = D3D11_BIND_INDEX_BUFFER;
    ibd.CPUAccessFlags = 0;
    ibd.MiscFlags = 0;
    ibd.StructureByteStride = 0;

    D3D11_SUBRESOURCE_DATA iinit = {};
    iinit.pSysMem = g_cubeIndices;
    iinit.SysMemPitch = 0;
    iinit.SysMemSlicePitch = 0;

    ID3D11Buffer* ib = nullptr;
    DX_CHECK(g_device->CreateBuffer(&ibd, &iinit, &ib));
    g_indexBuffer = D3DRefCounted<ID3D11Buffer>(ib);
}

void InitStates() {
    D3D11_DEPTH_STENCIL_DESC dsNormalDesc = {};
    dsNormalDesc.DepthEnable = TRUE;
    dsNormalDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
    dsNormalDesc.DepthFunc = D3D11_COMPARISON_LESS;
    dsNormalDesc.StencilEnable = FALSE;
    dsNormalDesc.StencilReadMask = 0xFF;
    dsNormalDesc.StencilWriteMask = 0xFF;

    ID3D11DepthStencilState* dssNormal = nullptr;
    DX_CHECK(g_device->CreateDepthStencilState(&dsNormalDesc, &dssNormal));
    g_dssNormal = D3DRefCounted<ID3D11DepthStencilState>(dssNormal);

    D3D11_DEPTH_STENCIL_DESC dsWriteDesc = {};
    dsWriteDesc.DepthEnable = TRUE;
    dsWriteDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
    dsWriteDesc.DepthFunc = D3D11_COMPARISON_LESS;
    dsWriteDesc.StencilEnable = TRUE;
    dsWriteDesc.StencilReadMask = 0xFF;
    dsWriteDesc.StencilWriteMask = 0xFF;
    dsWriteDesc.FrontFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
    dsWriteDesc.FrontFace.StencilDepthFailOp = D3D11_STENCIL_OP_KEEP;
    dsWriteDesc.FrontFace.StencilPassOp = D3D11_STENCIL_OP_REPLACE;
    dsWriteDesc.FrontFace.StencilFunc = D3D11_COMPARISON_ALWAYS;
    dsWriteDesc.BackFace = dsWriteDesc.FrontFace;

    ID3D11DepthStencilState* dssWrite = nullptr;
    DX_CHECK(g_device->CreateDepthStencilState(&dsWriteDesc, &dssWrite));
    g_dssWriteStencil = D3DRefCounted<ID3D11DepthStencilState>(dssWrite);

    D3D11_DEPTH_STENCIL_DESC dsOutlineDesc = {};
    dsOutlineDesc.DepthEnable = TRUE;
    dsOutlineDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    dsOutlineDesc.DepthFunc = D3D11_COMPARISON_LESS;
    dsOutlineDesc.StencilEnable = TRUE;
    dsOutlineDesc.StencilReadMask = 0xFF;
    dsOutlineDesc.StencilWriteMask = 0xFF;
    dsOutlineDesc.FrontFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
    dsOutlineDesc.FrontFace.StencilDepthFailOp = D3D11_STENCIL_OP_KEEP;
    dsOutlineDesc.FrontFace.StencilPassOp = D3D11_STENCIL_OP_KEEP;
    dsOutlineDesc.FrontFace.StencilFunc = D3D11_COMPARISON_NOT_EQUAL;
    dsOutlineDesc.BackFace = dsOutlineDesc.FrontFace;

    ID3D11DepthStencilState* dssOutline = nullptr;
    DX_CHECK(g_device->CreateDepthStencilState(&dsOutlineDesc, &dssOutline));
    g_dssDrawOutline = D3DRefCounted<ID3D11DepthStencilState>(dssOutline);

    D3D11_RASTERIZER_DESC rsDesc = {};
    rsDesc.FillMode = D3D11_FILL_SOLID;
    rsDesc.CullMode = D3D11_CULL_BACK;
    rsDesc.FrontCounterClockwise = FALSE;
    rsDesc.DepthClipEnable = TRUE;
    rsDesc.ScissorEnable = FALSE;
    rsDesc.MultisampleEnable = FALSE;
    rsDesc.AntialiasedLineEnable = FALSE;

    ID3D11RasterizerState* rs = nullptr;
    DX_CHECK(g_device->CreateRasterizerState(&rsDesc, &rs));
    g_rsSolid = D3DRefCounted<ID3D11RasterizerState>(rs);

    D3D11_BLEND_DESC bsDesc = {};
    bsDesc.AlphaToCoverageEnable = FALSE;
    bsDesc.IndependentBlendEnable = FALSE;
    bsDesc.RenderTarget[0].BlendEnable = FALSE;
    bsDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
    bsDesc.RenderTarget[0].DestBlend = D3D11_BLEND_ZERO;
    bsDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    bsDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    bsDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
    bsDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    bsDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

    ID3D11BlendState* bs = nullptr;
    DX_CHECK(g_device->CreateBlendState(&bsDesc, &bs));
    g_bsOpaque = D3DRefCounted<ID3D11BlendState>(bs);
}

void UpdateCamera(float deltaTime) {
    float distanceDelta = g_targetCameraDistance - g_cameraDistance;
    g_cameraDistance += distanceDelta * SMOOTHING_FACTOR * deltaTime;

    if (g_cameraDistance < 1.0f) g_cameraDistance = 1.0f;
    if (g_cameraDistance > 20.0f) g_cameraDistance = 20.0f;
}

void UpdateCubeRotation(float deltaTime) {
    float rotationDeltaX = g_targetCubeRotationX - g_cubeRotationX;
    float rotationDeltaY = g_targetCubeRotationY - g_cubeRotationY;

    g_cubeRotationX += rotationDeltaX * SMOOTHING_FACTOR * deltaTime;
    g_cubeRotationY += rotationDeltaY * SMOOTHING_FACTOR * deltaTime;
}

void Render() {
    DX_ASSERT(g_context.Get());
    DX_ASSERT(g_renderTargetView.Get());
    DX_ASSERT(g_depthStencilView.Get());

    float clearColor[4] = { 0.1f, 0.1f, 0.2f, 1.0f };
    g_context->ClearRenderTargetView(g_renderTargetView.Get(), clearColor);
    g_context->ClearDepthStencilView(g_depthStencilView.Get(),
        D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);

    g_context->VSSetShader(g_vertexShader.Get(), nullptr, 0);
    g_context->PSSetShader(g_pixelShader.Get(), nullptr, 0);
    g_context->IASetInputLayout(g_inputLayout.Get());
    g_context->OMSetBlendState(g_bsOpaque.Get(), nullptr, 0xFFFFFFFF);

    UINT stride = sizeof(Vertex);
    UINT offset = 0;
    g_context->IASetVertexBuffers(0, 1, g_vertexBuffer.GetAddressOf(), &stride, &offset);
    g_context->IASetIndexBuffer(g_indexBuffer.Get(), DXGI_FORMAT_R16_UINT, 0);
    g_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    XMMATRIX rotationX = XMMatrixRotationX(g_cubeRotationX);
    XMMATRIX rotationY = XMMatrixRotationY(g_cubeRotationY);
    XMMATRIX world = rotationY * rotationX;

    XMFLOAT3 camPos;
    camPos.x = g_cameraDistance * cosf(g_cameraPitch) * sinf(g_cameraYaw);
    camPos.y = g_cameraDistance * sinf(g_cameraPitch);
    camPos.z = g_cameraDistance * cosf(g_cameraPitch) * cosf(g_cameraYaw);

    XMVECTOR eyePos = XMLoadFloat3(&camPos);
    XMVECTOR focusPos = XMVectorSet(0.0f, 0.0f, 0.0f, 0.0f);
    XMVECTOR upDir = XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);

    XMMATRIX view = XMMatrixLookAtLH(eyePos, focusPos, upDir);
    XMMATRIX proj = GetAdjustedProjectionMatrix();

    if (g_showOutline) {
        g_context->OMSetDepthStencilState(g_dssWriteStencil.Get(), 1);
        g_context->RSSetState(g_rsSolid.Get());

        D3D11_MAPPED_SUBRESOURCE mapped;
        DX_CHECK(g_context->Map(g_constantBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped));

        ConstantBuffer* cb = static_cast<ConstantBuffer*>(mapped.pData);
        cb->worldViewProj = XMMatrixTranspose(world * view * proj);
        cb->color = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
        cb->debugInfo = XMFLOAT4(0.0f, 0.0f, 0.0f, 1.0f);

        g_context->Unmap(g_constantBuffer.Get(), 0);

        g_context->VSSetConstantBuffers(0, 1, g_constantBuffer.GetAddressOf());
        g_context->PSSetConstantBuffers(0, 1, g_constantBuffer.GetAddressOf());
        g_context->DrawIndexed(36, 0, 0);

        g_context->OMSetDepthStencilState(g_dssDrawOutline.Get(), 1);
        XMMATRIX scaledWorld = world * XMMatrixScaling(1.05f, 1.05f, 1.05f);

        DX_CHECK(g_context->Map(g_constantBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped));
        cb = static_cast<ConstantBuffer*>(mapped.pData);
        cb->worldViewProj = XMMatrixTranspose(scaledWorld * view * proj);
        cb->color = XMFLOAT4(0.0f, 0.0f, 0.0f, 1.0f);
        cb->debugInfo = XMFLOAT4(1.0f, 0.0f, 0.0f, 1.0f);

        g_context->Unmap(g_constantBuffer.Get(), 0);
        g_context->DrawIndexed(36, 0, 0);
    }
    else {
        g_context->OMSetDepthStencilState(g_dssNormal.Get(), 0);
        g_context->RSSetState(g_rsSolid.Get());

        D3D11_MAPPED_SUBRESOURCE mapped;
        DX_CHECK(g_context->Map(g_constantBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped));

        ConstantBuffer* cb = static_cast<ConstantBuffer*>(mapped.pData);
        cb->worldViewProj = XMMatrixTranspose(world * view * proj);
        cb->color = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
        cb->debugInfo = XMFLOAT4(0.0f, 1.0f, 0.0f, 1.0f);

        g_context->Unmap(g_constantBuffer.Get(), 0);

        g_context->VSSetConstantBuffers(0, 1, g_constantBuffer.GetAddressOf());
        g_context->PSSetConstantBuffers(0, 1, g_constantBuffer.GetAddressOf());

        g_context->DrawIndexed(36, 0, 0);
    }

    DX_CHECK(g_swapChain->Present(1, 0));
}

void Cleanup() {
    g_context->ClearState();

    g_bsOpaque = nullptr;
    g_rsSolid = nullptr;
    g_dssDrawOutline = nullptr;
    g_dssWriteStencil = nullptr;
    g_dssNormal = nullptr;

    g_constantBuffer = nullptr;
    g_indexBuffer = nullptr;
    g_vertexBuffer = nullptr;
    g_inputLayout = nullptr;
    g_pixelShader = nullptr;
    g_vertexShader = nullptr;

    g_depthStencilView = nullptr;
    g_depthStencilBuffer = nullptr;
    g_renderTargetView = nullptr;
    g_swapChain = nullptr;
    g_context = nullptr;
    g_device = nullptr;

#ifdef _DEBUG
    DebugTracker::CheckLeaks();
#endif
}

std::unordered_map<void*, size_t> DebugTracker::s_allocations;
std::atomic<size_t> DebugTracker::s_totalMemory(0);