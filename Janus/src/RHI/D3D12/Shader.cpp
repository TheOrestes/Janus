#include "RHI/D3D12/Shader.h"
#include "Core/FileSystem.h"

namespace JN::D3D12::Shader
{
    static IDxcUtils* G_pUtils = nullptr;
    static IDxcCompiler3* G_pCompiler = nullptr;
    static IDxcValidator* G_pValidator = nullptr;

    //-----------------------------------------------------------------------------------------------------------------
    void Init()
    {
        JN_CHECK_HRESULT(DxcCreateInstance(CLSID_DxcUtils, IID_PPV_ARGS(&G_pUtils)));
        JN_CHECK_HRESULT(DxcCreateInstance(CLSID_DxcCompiler, IID_PPV_ARGS(&G_pCompiler)));
        JN_CHECK_HRESULT(DxcCreateInstance(CLSID_DxcValidator, IID_PPV_ARGS(&G_pValidator)));

        JN_LOG_DEBUG("DXC created...");
    }

    //-----------------------------------------------------------------------------------------------------------------
    void Shutdown()
    {
        SafeRelease(G_pValidator);
        SafeRelease(G_pCompiler);
        SafeRelease(G_pUtils);
    }

    //-----------------------------------------------------------------------------------------------------------------
    // DXC puts warnings in the same blob as errors, so we log it on success too.
    static void LogMessages(const char* szAsset, IDxcBlobUtf8* pMessages, bool bFailed)
    {
        if (pMessages == nullptr || pMessages->GetStringLength() == 0)
        {
            return;
        }

        if (bFailed)
        {
            JN_LOG_ERROR("{}: {}", szAsset, pMessages->GetStringPointer());
        }
        else
        {
            JN_LOG_WARN("{}: {}", szAsset, pMessages->GetStringPointer());
        }
    }

    //-----------------------------------------------------------------------------------------------------------------
    IDxcBlob* Compile(const char* szAssetName, const wchar_t* wszEntry, const wchar_t* wszTarget)
    {
        std::vector<char> source;
        if (!ReadAssetFile(szAssetName, source))
        {
            JN_LOG_ERROR("Shader: cannot read {}", szAssetName);
            return nullptr;
        }

        DxcBuffer buffer = {};
        buffer.Ptr = source.data();
        buffer.Size = source.size();
        buffer.Encoding = DXC_CP_UTF8;

        const wchar_t* arrArgs[] = { L"-E", wszEntry, L"-T", wszTarget, L"-HV", L"2021", L"-Zi", L"-Od", L"-Qembed_debug" };

        IDxcResult* pResult = nullptr;
        JN_CHECK_HRESULT(G_pCompiler->Compile(&buffer, arrArgs, _countof(arrArgs), nullptr, IID_PPV_ARGS(&pResult)));

        HRESULT hrCompile = S_OK;
        JN_CHECK_HRESULT(pResult->GetStatus(&hrCompile));

        IDxcBlobUtf8* pErrors = nullptr;
        pResult->GetOutput(DXC_OUT_ERRORS, IID_PPV_ARGS(&pErrors), nullptr);
        LogMessages(szAssetName, pErrors, FAILED(hrCompile));
        SafeRelease(pErrors);

        if (FAILED(hrCompile))
        {
            SafeRelease(pResult);
            return nullptr;
        }

        IDxcBlob* pObject = nullptr;
        JN_CHECK_HRESULT(pResult->GetOutput(DXC_OUT_OBJECT, IID_PPV_ARGS(&pObject), nullptr));
        SafeRelease(pResult);

        // Validate + sign. InPlaceEdit lets the validator write the hash into pObject itself.
        IDxcOperationResult* pValidation = nullptr;
        JN_CHECK_HRESULT(G_pValidator->Validate(pObject, DxcValidatorFlags_InPlaceEdit, &pValidation));

        HRESULT hrValidate = S_OK;
        JN_CHECK_HRESULT(pValidation->GetStatus(&hrValidate));
        if (FAILED(hrValidate))
        {
            IDxcBlobEncoding* pRaw = nullptr;
            IDxcBlobUtf8* pText = nullptr;
            pValidation->GetErrorBuffer(&pRaw);
            if (pRaw != nullptr)
            {
                G_pUtils->GetBlobAsUtf8(pRaw, &pText);
            }
            LogMessages(szAssetName, pText, true);
            SafeRelease(pText);
            SafeRelease(pRaw);
            SafeRelease(pValidation);
            SafeRelease(pObject);
            return nullptr;
        }

        // shortcut: assumes GetResult may return null after an in-place edit, then pObject IS the signed blob; confirm in B6.
        IDxcBlob* pSigned = nullptr;
        pValidation->GetResult(&pSigned);
        SafeRelease(pValidation);
        if (pSigned == nullptr)
        {
            return pObject;
        }

        SafeRelease(pObject);
        return pSigned;
    }
}