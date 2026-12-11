#include "stdafx.h"
#include <playfab/services/PFInventory.h>
#include "Generated/Inventory.h"
#include "ApiXAsyncProvider.h"
#include "GlobalState.h"
#include <playfab/core/cpp/Entity.h>
#include "ApiHelpers.h"

using namespace PlayFab;
using namespace PlayFab::Inventory;

extern "C"
{

PF_API PFInventoryAddInventoryItemsAsync(
    _In_ PFEntityHandle contextHandle,
    _In_ const PFInventoryAddInventoryItemsRequest* request,
    _In_ XAsyncBlock* async
) noexcept
{
    RETURN_HR_INVALIDARG_IF_NULL(request);

    return AsyncApiImpl(async, XASYNC_IDENTITY(PFInventoryAddInventoryItemsAsync), [&](SharedPtr<GlobalState> state)
    {
        auto provider = MakeProvider(
            state->RunContext().DeriveOnQueue(async->queue),
            async,
            XASYNC_IDENTITY(PFInventoryAddInventoryItemsAsync),
            std::bind(&InventoryAPI::AddInventoryItems, Entity::Duplicate(contextHandle), *request, std::placeholders::_1)
        );
        return XAsyncProviderBase::Run(std::move(provider));
    });
}

PF_API PFInventoryAddInventoryItemsGetResultSize(
    _In_ XAsyncBlock* async,
    _Out_ size_t* bufferSize
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryAddInventoryItemsGetResultSize), [&]()
    {
        return XAsyncGetResultSize(async, bufferSize);
    });
}

PF_API PFInventoryAddInventoryItemsGetResult(
    _In_ XAsyncBlock* async,
    _In_ size_t bufferSize,
    _Out_writes_bytes_to_(bufferSize, *bufferUsed) void* buffer,
    _Outptr_ PFInventoryAddInventoryItemsResponse** result,
    _Out_opt_ size_t* bufferUsed
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryAddInventoryItemsGetResult), [&]()
    {
        RETURN_HR_INVALIDARG_IF_NULL(result);
        *result = nullptr;

        RETURN_IF_FAILED(XAsyncGetResult(async, nullptr, bufferSize, buffer, bufferUsed));
        *result = static_cast<PFInventoryAddInventoryItemsResponse*>(buffer);

        return S_OK;
    });
}

PF_API PFInventoryDeleteInventoryCollectionAsync(
    _In_ PFEntityHandle contextHandle,
    _In_ const PFInventoryDeleteInventoryCollectionRequest* request,
    _In_ XAsyncBlock* async
) noexcept
{
    RETURN_HR_INVALIDARG_IF_NULL(request);

    return AsyncApiImpl(async, XASYNC_IDENTITY(PFInventoryDeleteInventoryCollectionAsync), [&](SharedPtr<GlobalState> state)
    {
        auto provider = MakeProvider(
            state->RunContext().DeriveOnQueue(async->queue),
            async,
            XASYNC_IDENTITY(PFInventoryDeleteInventoryCollectionAsync),
            std::bind(&InventoryAPI::DeleteInventoryCollection, Entity::Duplicate(contextHandle), *request, std::placeholders::_1)
        );
        return XAsyncProviderBase::Run(std::move(provider));
    });
}

PF_API PFInventoryDeleteInventoryItemsAsync(
    _In_ PFEntityHandle contextHandle,
    _In_ const PFInventoryDeleteInventoryItemsRequest* request,
    _In_ XAsyncBlock* async
) noexcept
{
    RETURN_HR_INVALIDARG_IF_NULL(request);

    return AsyncApiImpl(async, XASYNC_IDENTITY(PFInventoryDeleteInventoryItemsAsync), [&](SharedPtr<GlobalState> state)
    {
        auto provider = MakeProvider(
            state->RunContext().DeriveOnQueue(async->queue),
            async,
            XASYNC_IDENTITY(PFInventoryDeleteInventoryItemsAsync),
            std::bind(&InventoryAPI::DeleteInventoryItems, Entity::Duplicate(contextHandle), *request, std::placeholders::_1)
        );
        return XAsyncProviderBase::Run(std::move(provider));
    });
}

PF_API PFInventoryDeleteInventoryItemsGetResultSize(
    _In_ XAsyncBlock* async,
    _Out_ size_t* bufferSize
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryDeleteInventoryItemsGetResultSize), [&]()
    {
        return XAsyncGetResultSize(async, bufferSize);
    });
}

PF_API PFInventoryDeleteInventoryItemsGetResult(
    _In_ XAsyncBlock* async,
    _In_ size_t bufferSize,
    _Out_writes_bytes_to_(bufferSize, *bufferUsed) void* buffer,
    _Outptr_ PFInventoryDeleteInventoryItemsResponse** result,
    _Out_opt_ size_t* bufferUsed
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryDeleteInventoryItemsGetResult), [&]()
    {
        RETURN_HR_INVALIDARG_IF_NULL(result);
        *result = nullptr;

        RETURN_IF_FAILED(XAsyncGetResult(async, nullptr, bufferSize, buffer, bufferUsed));
        *result = static_cast<PFInventoryDeleteInventoryItemsResponse*>(buffer);

        return S_OK;
    });
}

PF_API PFInventoryExecuteInventoryOperationsAsync(
    _In_ PFEntityHandle contextHandle,
    _In_ const PFInventoryExecuteInventoryOperationsRequest* request,
    _In_ XAsyncBlock* async
) noexcept
{
    RETURN_HR_INVALIDARG_IF_NULL(request);

    return AsyncApiImpl(async, XASYNC_IDENTITY(PFInventoryExecuteInventoryOperationsAsync), [&](SharedPtr<GlobalState> state)
    {
        auto provider = MakeProvider(
            state->RunContext().DeriveOnQueue(async->queue),
            async,
            XASYNC_IDENTITY(PFInventoryExecuteInventoryOperationsAsync),
            std::bind(&InventoryAPI::ExecuteInventoryOperations, Entity::Duplicate(contextHandle), *request, std::placeholders::_1)
        );
        return XAsyncProviderBase::Run(std::move(provider));
    });
}

PF_API PFInventoryExecuteInventoryOperationsGetResultSize(
    _In_ XAsyncBlock* async,
    _Out_ size_t* bufferSize
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryExecuteInventoryOperationsGetResultSize), [&]()
    {
        return XAsyncGetResultSize(async, bufferSize);
    });
}

PF_API PFInventoryExecuteInventoryOperationsGetResult(
    _In_ XAsyncBlock* async,
    _In_ size_t bufferSize,
    _Out_writes_bytes_to_(bufferSize, *bufferUsed) void* buffer,
    _Outptr_ PFInventoryExecuteInventoryOperationsResponse** result,
    _Out_opt_ size_t* bufferUsed
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryExecuteInventoryOperationsGetResult), [&]()
    {
        RETURN_HR_INVALIDARG_IF_NULL(result);
        *result = nullptr;

        RETURN_IF_FAILED(XAsyncGetResult(async, nullptr, bufferSize, buffer, bufferUsed));
        *result = static_cast<PFInventoryExecuteInventoryOperationsResponse*>(buffer);

        return S_OK;
    });
}

#if HC_PLATFORM == HC_PLATFORM_GDK
PF_API PFInventoryExecuteTransferOperationsAsync(
    _In_ PFEntityHandle contextHandle,
    _In_ const PFInventoryExecuteTransferOperationsRequest* request,
    _In_ XAsyncBlock* async
) noexcept
{
    RETURN_HR_INVALIDARG_IF_NULL(request);

    return AsyncApiImpl(async, XASYNC_IDENTITY(PFInventoryExecuteTransferOperationsAsync), [&](SharedPtr<GlobalState> state)
    {
        auto provider = MakeProvider(
            state->RunContext().DeriveOnQueue(async->queue),
            async,
            XASYNC_IDENTITY(PFInventoryExecuteTransferOperationsAsync),
            std::bind(&InventoryAPI::ExecuteTransferOperations, Entity::Duplicate(contextHandle), *request, std::placeholders::_1)
        );
        return XAsyncProviderBase::Run(std::move(provider));
    });
}

PF_API PFInventoryExecuteTransferOperationsGetResultSize(
    _In_ XAsyncBlock* async,
    _Out_ size_t* bufferSize
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryExecuteTransferOperationsGetResultSize), [&]()
    {
        return XAsyncGetResultSize(async, bufferSize);
    });
}

PF_API PFInventoryExecuteTransferOperationsGetResult(
    _In_ XAsyncBlock* async,
    _In_ size_t bufferSize,
    _Out_writes_bytes_to_(bufferSize, *bufferUsed) void* buffer,
    _Outptr_ PFInventoryExecuteTransferOperationsResponse** result,
    _Out_opt_ size_t* bufferUsed
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryExecuteTransferOperationsGetResult), [&]()
    {
        RETURN_HR_INVALIDARG_IF_NULL(result);
        *result = nullptr;

        RETURN_IF_FAILED(XAsyncGetResult(async, nullptr, bufferSize, buffer, bufferUsed));
        *result = static_cast<PFInventoryExecuteTransferOperationsResponse*>(buffer);

        return S_OK;
    });
}
#endif

PF_API PFInventoryGetInventoryCollectionIdsAsync(
    _In_ PFEntityHandle contextHandle,
    _In_ const PFInventoryGetInventoryCollectionIdsRequest* request,
    _In_ XAsyncBlock* async
) noexcept
{
    RETURN_HR_INVALIDARG_IF_NULL(request);

    return AsyncApiImpl(async, XASYNC_IDENTITY(PFInventoryGetInventoryCollectionIdsAsync), [&](SharedPtr<GlobalState> state)
    {
        auto provider = MakeProvider(
            state->RunContext().DeriveOnQueue(async->queue),
            async,
            XASYNC_IDENTITY(PFInventoryGetInventoryCollectionIdsAsync),
            std::bind(&InventoryAPI::GetInventoryCollectionIds, Entity::Duplicate(contextHandle), *request, std::placeholders::_1)
        );
        return XAsyncProviderBase::Run(std::move(provider));
    });
}

PF_API PFInventoryGetInventoryCollectionIdsGetResultSize(
    _In_ XAsyncBlock* async,
    _Out_ size_t* bufferSize
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryGetInventoryCollectionIdsGetResultSize), [&]()
    {
        return XAsyncGetResultSize(async, bufferSize);
    });
}

PF_API PFInventoryGetInventoryCollectionIdsGetResult(
    _In_ XAsyncBlock* async,
    _In_ size_t bufferSize,
    _Out_writes_bytes_to_(bufferSize, *bufferUsed) void* buffer,
    _Outptr_ PFInventoryGetInventoryCollectionIdsResponse** result,
    _Out_opt_ size_t* bufferUsed
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryGetInventoryCollectionIdsGetResult), [&]()
    {
        RETURN_HR_INVALIDARG_IF_NULL(result);
        *result = nullptr;

        RETURN_IF_FAILED(XAsyncGetResult(async, nullptr, bufferSize, buffer, bufferUsed));
        *result = static_cast<PFInventoryGetInventoryCollectionIdsResponse*>(buffer);

        return S_OK;
    });
}

PF_API PFInventoryGetInventoryItemsAsync(
    _In_ PFEntityHandle contextHandle,
    _In_ const PFInventoryGetInventoryItemsRequest* request,
    _In_ XAsyncBlock* async
) noexcept
{
    RETURN_HR_INVALIDARG_IF_NULL(request);

    return AsyncApiImpl(async, XASYNC_IDENTITY(PFInventoryGetInventoryItemsAsync), [&](SharedPtr<GlobalState> state)
    {
        auto provider = MakeProvider(
            state->RunContext().DeriveOnQueue(async->queue),
            async,
            XASYNC_IDENTITY(PFInventoryGetInventoryItemsAsync),
            std::bind(&InventoryAPI::GetInventoryItems, Entity::Duplicate(contextHandle), *request, std::placeholders::_1)
        );
        return XAsyncProviderBase::Run(std::move(provider));
    });
}

PF_API PFInventoryGetInventoryItemsGetResultSize(
    _In_ XAsyncBlock* async,
    _Out_ size_t* bufferSize
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryGetInventoryItemsGetResultSize), [&]()
    {
        return XAsyncGetResultSize(async, bufferSize);
    });
}

PF_API PFInventoryGetInventoryItemsGetResult(
    _In_ XAsyncBlock* async,
    _In_ size_t bufferSize,
    _Out_writes_bytes_to_(bufferSize, *bufferUsed) void* buffer,
    _Outptr_ PFInventoryGetInventoryItemsResponse** result,
    _Out_opt_ size_t* bufferUsed
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryGetInventoryItemsGetResult), [&]()
    {
        RETURN_HR_INVALIDARG_IF_NULL(result);
        *result = nullptr;

        RETURN_IF_FAILED(XAsyncGetResult(async, nullptr, bufferSize, buffer, bufferUsed));
        *result = static_cast<PFInventoryGetInventoryItemsResponse*>(buffer);

        return S_OK;
    });
}

#if HC_PLATFORM == HC_PLATFORM_GDK
PF_API PFInventoryGetInventoryOperationStatusAsync(
    _In_ PFEntityHandle contextHandle,
    _In_ const PFInventoryGetInventoryOperationStatusRequest* request,
    _In_ XAsyncBlock* async
) noexcept
{
    RETURN_HR_INVALIDARG_IF_NULL(request);

    return AsyncApiImpl(async, XASYNC_IDENTITY(PFInventoryGetInventoryOperationStatusAsync), [&](SharedPtr<GlobalState> state)
    {
        auto provider = MakeProvider(
            state->RunContext().DeriveOnQueue(async->queue),
            async,
            XASYNC_IDENTITY(PFInventoryGetInventoryOperationStatusAsync),
            std::bind(&InventoryAPI::GetInventoryOperationStatus, Entity::Duplicate(contextHandle), *request, std::placeholders::_1)
        );
        return XAsyncProviderBase::Run(std::move(provider));
    });
}

PF_API PFInventoryGetInventoryOperationStatusGetResultSize(
    _In_ XAsyncBlock* async,
    _Out_ size_t* bufferSize
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryGetInventoryOperationStatusGetResultSize), [&]()
    {
        return XAsyncGetResultSize(async, bufferSize);
    });
}

PF_API PFInventoryGetInventoryOperationStatusGetResult(
    _In_ XAsyncBlock* async,
    _In_ size_t bufferSize,
    _Out_writes_bytes_to_(bufferSize, *bufferUsed) void* buffer,
    _Outptr_ PFInventoryGetInventoryOperationStatusResponse** result,
    _Out_opt_ size_t* bufferUsed
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryGetInventoryOperationStatusGetResult), [&]()
    {
        RETURN_HR_INVALIDARG_IF_NULL(result);
        *result = nullptr;

        RETURN_IF_FAILED(XAsyncGetResult(async, nullptr, bufferSize, buffer, bufferUsed));
        *result = static_cast<PFInventoryGetInventoryOperationStatusResponse*>(buffer);

        return S_OK;
    });
}
#endif

#if HC_PLATFORM == HC_PLATFORM_GDK || HC_PLATFORM == HC_PLATFORM_LINUX || HC_PLATFORM == HC_PLATFORM_MAC
PF_API PFInventoryGetTransactionHistoryAsync(
    _In_ PFEntityHandle contextHandle,
    _In_ const PFInventoryGetTransactionHistoryRequest* request,
    _In_ XAsyncBlock* async
) noexcept
{
    RETURN_HR_INVALIDARG_IF_NULL(request);

    return AsyncApiImpl(async, XASYNC_IDENTITY(PFInventoryGetTransactionHistoryAsync), [&](SharedPtr<GlobalState> state)
    {
        auto provider = MakeProvider(
            state->RunContext().DeriveOnQueue(async->queue),
            async,
            XASYNC_IDENTITY(PFInventoryGetTransactionHistoryAsync),
            std::bind(&InventoryAPI::GetTransactionHistory, Entity::Duplicate(contextHandle), *request, std::placeholders::_1)
        );
        return XAsyncProviderBase::Run(std::move(provider));
    });
}

PF_API PFInventoryGetTransactionHistoryGetResultSize(
    _In_ XAsyncBlock* async,
    _Out_ size_t* bufferSize
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryGetTransactionHistoryGetResultSize), [&]()
    {
        return XAsyncGetResultSize(async, bufferSize);
    });
}

PF_API PFInventoryGetTransactionHistoryGetResult(
    _In_ XAsyncBlock* async,
    _In_ size_t bufferSize,
    _Out_writes_bytes_to_(bufferSize, *bufferUsed) void* buffer,
    _Outptr_ PFInventoryGetTransactionHistoryResponse** result,
    _Out_opt_ size_t* bufferUsed
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryGetTransactionHistoryGetResult), [&]()
    {
        RETURN_HR_INVALIDARG_IF_NULL(result);
        *result = nullptr;

        RETURN_IF_FAILED(XAsyncGetResult(async, nullptr, bufferSize, buffer, bufferUsed));
        *result = static_cast<PFInventoryGetTransactionHistoryResponse*>(buffer);

        return S_OK;
    });
}
#endif

#if 0
PF_API PFInventoryGetXsollaPaymentTokenAsync(
    _In_ PFEntityHandle contextHandle,
    _In_ const PFInventoryGetXsollaPaymentTokenRequest* request,
    _In_ XAsyncBlock* async
) noexcept
{
    RETURN_HR_INVALIDARG_IF_NULL(request);

    return AsyncApiImpl(async, XASYNC_IDENTITY(PFInventoryGetXsollaPaymentTokenAsync), [&](SharedPtr<GlobalState> state)
    {
        auto provider = MakeProvider(
            state->RunContext().DeriveOnQueue(async->queue),
            async,
            XASYNC_IDENTITY(PFInventoryGetXsollaPaymentTokenAsync),
            std::bind(&InventoryAPI::GetXsollaPaymentToken, Entity::Duplicate(contextHandle), *request, std::placeholders::_1)
        );
        return XAsyncProviderBase::Run(std::move(provider));
    });
}

PF_API PFInventoryGetXsollaPaymentTokenGetResultSize(
    _In_ XAsyncBlock* async,
    _Out_ size_t* bufferSize
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryGetXsollaPaymentTokenGetResultSize), [&]()
    {
        return XAsyncGetResultSize(async, bufferSize);
    });
}

PF_API PFInventoryGetXsollaPaymentTokenGetResult(
    _In_ XAsyncBlock* async,
    _In_ size_t bufferSize,
    _Out_writes_bytes_to_(bufferSize, *bufferUsed) void* buffer,
    _Outptr_ PFInventoryGetXsollaPaymentTokenResponse** result,
    _Out_opt_ size_t* bufferUsed
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryGetXsollaPaymentTokenGetResult), [&]()
    {
        RETURN_HR_INVALIDARG_IF_NULL(result);
        *result = nullptr;

        RETURN_IF_FAILED(XAsyncGetResult(async, nullptr, bufferSize, buffer, bufferUsed));
        *result = static_cast<PFInventoryGetXsollaPaymentTokenResponse*>(buffer);

        return S_OK;
    });
}
#endif

PF_API PFInventoryPurchaseInventoryItemsAsync(
    _In_ PFEntityHandle contextHandle,
    _In_ const PFInventoryPurchaseInventoryItemsRequest* request,
    _In_ XAsyncBlock* async
) noexcept
{
    RETURN_HR_INVALIDARG_IF_NULL(request);

    return AsyncApiImpl(async, XASYNC_IDENTITY(PFInventoryPurchaseInventoryItemsAsync), [&](SharedPtr<GlobalState> state)
    {
        auto provider = MakeProvider(
            state->RunContext().DeriveOnQueue(async->queue),
            async,
            XASYNC_IDENTITY(PFInventoryPurchaseInventoryItemsAsync),
            std::bind(&InventoryAPI::PurchaseInventoryItems, Entity::Duplicate(contextHandle), *request, std::placeholders::_1)
        );
        return XAsyncProviderBase::Run(std::move(provider));
    });
}

PF_API PFInventoryPurchaseInventoryItemsGetResultSize(
    _In_ XAsyncBlock* async,
    _Out_ size_t* bufferSize
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryPurchaseInventoryItemsGetResultSize), [&]()
    {
        return XAsyncGetResultSize(async, bufferSize);
    });
}

PF_API PFInventoryPurchaseInventoryItemsGetResult(
    _In_ XAsyncBlock* async,
    _In_ size_t bufferSize,
    _Out_writes_bytes_to_(bufferSize, *bufferUsed) void* buffer,
    _Outptr_ PFInventoryPurchaseInventoryItemsResponse** result,
    _Out_opt_ size_t* bufferUsed
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryPurchaseInventoryItemsGetResult), [&]()
    {
        RETURN_HR_INVALIDARG_IF_NULL(result);
        *result = nullptr;

        RETURN_IF_FAILED(XAsyncGetResult(async, nullptr, bufferSize, buffer, bufferUsed));
        *result = static_cast<PFInventoryPurchaseInventoryItemsResponse*>(buffer);

        return S_OK;
    });
}

#if HC_PLATFORM == HC_PLATFORM_GDK || HC_PLATFORM == HC_PLATFORM_IOS
PF_API PFInventoryRedeemAppleAppStoreInventoryItemsAsync(
    _In_ PFEntityHandle contextHandle,
    _In_ const PFInventoryRedeemAppleAppStoreInventoryItemsRequest* request,
    _In_ XAsyncBlock* async
) noexcept
{
    RETURN_HR_INVALIDARG_IF_NULL(request);

    return AsyncApiImpl(async, XASYNC_IDENTITY(PFInventoryRedeemAppleAppStoreInventoryItemsAsync), [&](SharedPtr<GlobalState> state)
    {
        auto provider = MakeProvider(
            state->RunContext().DeriveOnQueue(async->queue),
            async,
            XASYNC_IDENTITY(PFInventoryRedeemAppleAppStoreInventoryItemsAsync),
            std::bind(&InventoryAPI::RedeemAppleAppStoreInventoryItems, Entity::Duplicate(contextHandle), *request, std::placeholders::_1)
        );
        return XAsyncProviderBase::Run(std::move(provider));
    });
}

PF_API PFInventoryRedeemAppleAppStoreInventoryItemsGetResultSize(
    _In_ XAsyncBlock* async,
    _Out_ size_t* bufferSize
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryRedeemAppleAppStoreInventoryItemsGetResultSize), [&]()
    {
        return XAsyncGetResultSize(async, bufferSize);
    });
}

PF_API PFInventoryRedeemAppleAppStoreInventoryItemsGetResult(
    _In_ XAsyncBlock* async,
    _In_ size_t bufferSize,
    _Out_writes_bytes_to_(bufferSize, *bufferUsed) void* buffer,
    _Outptr_ PFInventoryRedeemAppleAppStoreInventoryItemsResponse** result,
    _Out_opt_ size_t* bufferUsed
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryRedeemAppleAppStoreInventoryItemsGetResult), [&]()
    {
        RETURN_HR_INVALIDARG_IF_NULL(result);
        *result = nullptr;

        RETURN_IF_FAILED(XAsyncGetResult(async, nullptr, bufferSize, buffer, bufferUsed));
        *result = static_cast<PFInventoryRedeemAppleAppStoreInventoryItemsResponse*>(buffer);

        return S_OK;
    });
}
#endif

#if HC_PLATFORM == HC_PLATFORM_GDK || HC_PLATFORM == HC_PLATFORM_ANDROID
PF_API PFInventoryRedeemGooglePlayInventoryItemsAsync(
    _In_ PFEntityHandle contextHandle,
    _In_ const PFInventoryRedeemGooglePlayInventoryItemsRequest* request,
    _In_ XAsyncBlock* async
) noexcept
{
    RETURN_HR_INVALIDARG_IF_NULL(request);

    return AsyncApiImpl(async, XASYNC_IDENTITY(PFInventoryRedeemGooglePlayInventoryItemsAsync), [&](SharedPtr<GlobalState> state)
    {
        auto provider = MakeProvider(
            state->RunContext().DeriveOnQueue(async->queue),
            async,
            XASYNC_IDENTITY(PFInventoryRedeemGooglePlayInventoryItemsAsync),
            std::bind(&InventoryAPI::RedeemGooglePlayInventoryItems, Entity::Duplicate(contextHandle), *request, std::placeholders::_1)
        );
        return XAsyncProviderBase::Run(std::move(provider));
    });
}

PF_API PFInventoryRedeemGooglePlayInventoryItemsGetResultSize(
    _In_ XAsyncBlock* async,
    _Out_ size_t* bufferSize
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryRedeemGooglePlayInventoryItemsGetResultSize), [&]()
    {
        return XAsyncGetResultSize(async, bufferSize);
    });
}

PF_API PFInventoryRedeemGooglePlayInventoryItemsGetResult(
    _In_ XAsyncBlock* async,
    _In_ size_t bufferSize,
    _Out_writes_bytes_to_(bufferSize, *bufferUsed) void* buffer,
    _Outptr_ PFInventoryRedeemGooglePlayInventoryItemsResponse** result,
    _Out_opt_ size_t* bufferUsed
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryRedeemGooglePlayInventoryItemsGetResult), [&]()
    {
        RETURN_HR_INVALIDARG_IF_NULL(result);
        *result = nullptr;

        RETURN_IF_FAILED(XAsyncGetResult(async, nullptr, bufferSize, buffer, bufferUsed));
        *result = static_cast<PFInventoryRedeemGooglePlayInventoryItemsResponse*>(buffer);

        return S_OK;
    });
}
#endif

#if HC_PLATFORM == HC_PLATFORM_GDK || HC_PLATFORM == HC_PLATFORM_LINUX || HC_PLATFORM == HC_PLATFORM_MAC
PF_API PFInventoryRedeemMicrosoftStoreInventoryItemsAsync(
    _In_ PFEntityHandle contextHandle,
    _In_ const PFInventoryRedeemMicrosoftStoreInventoryItemsRequest* request,
    _In_ XAsyncBlock* async
) noexcept
{
    RETURN_HR_INVALIDARG_IF_NULL(request);

    return AsyncApiImpl(async, XASYNC_IDENTITY(PFInventoryRedeemMicrosoftStoreInventoryItemsAsync), [&](SharedPtr<GlobalState> state)
    {
        auto provider = MakeProvider(
            state->RunContext().DeriveOnQueue(async->queue),
            async,
            XASYNC_IDENTITY(PFInventoryRedeemMicrosoftStoreInventoryItemsAsync),
            std::bind(&InventoryAPI::RedeemMicrosoftStoreInventoryItems, Entity::Duplicate(contextHandle), *request, std::placeholders::_1)
        );
        return XAsyncProviderBase::Run(std::move(provider));
    });
}

PF_API PFInventoryRedeemMicrosoftStoreInventoryItemsGetResultSize(
    _In_ XAsyncBlock* async,
    _Out_ size_t* bufferSize
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryRedeemMicrosoftStoreInventoryItemsGetResultSize), [&]()
    {
        return XAsyncGetResultSize(async, bufferSize);
    });
}

PF_API PFInventoryRedeemMicrosoftStoreInventoryItemsGetResult(
    _In_ XAsyncBlock* async,
    _In_ size_t bufferSize,
    _Out_writes_bytes_to_(bufferSize, *bufferUsed) void* buffer,
    _Outptr_ PFInventoryRedeemMicrosoftStoreInventoryItemsResponse** result,
    _Out_opt_ size_t* bufferUsed
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryRedeemMicrosoftStoreInventoryItemsGetResult), [&]()
    {
        RETURN_HR_INVALIDARG_IF_NULL(result);
        *result = nullptr;

        RETURN_IF_FAILED(XAsyncGetResult(async, nullptr, bufferSize, buffer, bufferUsed));
        *result = static_cast<PFInventoryRedeemMicrosoftStoreInventoryItemsResponse*>(buffer);

        return S_OK;
    });
}
#endif

#if HC_PLATFORM == HC_PLATFORM_GDK || HC_PLATFORM == HC_PLATFORM_NINTENDO_SWITCH || HC_PLATFORM == HC_PLATFORM_LINUX || HC_PLATFORM == HC_PLATFORM_MAC
PF_API PFInventoryRedeemNintendoEShopInventoryItemsAsync(
    _In_ PFEntityHandle contextHandle,
    _In_ const PFInventoryRedeemNintendoEShopInventoryItemsRequest* request,
    _In_ XAsyncBlock* async
) noexcept
{
    RETURN_HR_INVALIDARG_IF_NULL(request);

    return AsyncApiImpl(async, XASYNC_IDENTITY(PFInventoryRedeemNintendoEShopInventoryItemsAsync), [&](SharedPtr<GlobalState> state)
    {
        auto provider = MakeProvider(
            state->RunContext().DeriveOnQueue(async->queue),
            async,
            XASYNC_IDENTITY(PFInventoryRedeemNintendoEShopInventoryItemsAsync),
            std::bind(&InventoryAPI::RedeemNintendoEShopInventoryItems, Entity::Duplicate(contextHandle), *request, std::placeholders::_1)
        );
        return XAsyncProviderBase::Run(std::move(provider));
    });
}

PF_API PFInventoryRedeemNintendoEShopInventoryItemsGetResultSize(
    _In_ XAsyncBlock* async,
    _Out_ size_t* bufferSize
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryRedeemNintendoEShopInventoryItemsGetResultSize), [&]()
    {
        return XAsyncGetResultSize(async, bufferSize);
    });
}

PF_API PFInventoryRedeemNintendoEShopInventoryItemsGetResult(
    _In_ XAsyncBlock* async,
    _In_ size_t bufferSize,
    _Out_writes_bytes_to_(bufferSize, *bufferUsed) void* buffer,
    _Outptr_ PFInventoryRedeemNintendoEShopInventoryItemsResponse** result,
    _Out_opt_ size_t* bufferUsed
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryRedeemNintendoEShopInventoryItemsGetResult), [&]()
    {
        RETURN_HR_INVALIDARG_IF_NULL(result);
        *result = nullptr;

        RETURN_IF_FAILED(XAsyncGetResult(async, nullptr, bufferSize, buffer, bufferUsed));
        *result = static_cast<PFInventoryRedeemNintendoEShopInventoryItemsResponse*>(buffer);

        return S_OK;
    });
}
#endif

#if HC_PLATFORM == HC_PLATFORM_GDK || HC_PLATFORM == HC_PLATFORM_SONY_PLAYSTATION_4 || HC_PLATFORM == HC_PLATFORM_SONY_PLAYSTATION_5 || HC_PLATFORM == HC_PLATFORM_LINUX || HC_PLATFORM == HC_PLATFORM_MAC
PF_API PFInventoryRedeemPlayStationStoreInventoryItemsAsync(
    _In_ PFEntityHandle contextHandle,
    _In_ const PFInventoryRedeemPlayStationStoreInventoryItemsRequest* request,
    _In_ XAsyncBlock* async
) noexcept
{
    RETURN_HR_INVALIDARG_IF_NULL(request);

    return AsyncApiImpl(async, XASYNC_IDENTITY(PFInventoryRedeemPlayStationStoreInventoryItemsAsync), [&](SharedPtr<GlobalState> state)
    {
        auto provider = MakeProvider(
            state->RunContext().DeriveOnQueue(async->queue),
            async,
            XASYNC_IDENTITY(PFInventoryRedeemPlayStationStoreInventoryItemsAsync),
            std::bind(&InventoryAPI::RedeemPlayStationStoreInventoryItems, Entity::Duplicate(contextHandle), *request, std::placeholders::_1)
        );
        return XAsyncProviderBase::Run(std::move(provider));
    });
}

PF_API PFInventoryRedeemPlayStationStoreInventoryItemsGetResultSize(
    _In_ XAsyncBlock* async,
    _Out_ size_t* bufferSize
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryRedeemPlayStationStoreInventoryItemsGetResultSize), [&]()
    {
        return XAsyncGetResultSize(async, bufferSize);
    });
}

PF_API PFInventoryRedeemPlayStationStoreInventoryItemsGetResult(
    _In_ XAsyncBlock* async,
    _In_ size_t bufferSize,
    _Out_writes_bytes_to_(bufferSize, *bufferUsed) void* buffer,
    _Outptr_ PFInventoryRedeemPlayStationStoreInventoryItemsResponse** result,
    _Out_opt_ size_t* bufferUsed
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryRedeemPlayStationStoreInventoryItemsGetResult), [&]()
    {
        RETURN_HR_INVALIDARG_IF_NULL(result);
        *result = nullptr;

        RETURN_IF_FAILED(XAsyncGetResult(async, nullptr, bufferSize, buffer, bufferUsed));
        *result = static_cast<PFInventoryRedeemPlayStationStoreInventoryItemsResponse*>(buffer);

        return S_OK;
    });
}
#endif

#if HC_PLATFORM == HC_PLATFORM_GDK || HC_PLATFORM == HC_PLATFORM_LINUX || HC_PLATFORM == HC_PLATFORM_MAC
PF_API PFInventoryRedeemSteamInventoryItemsAsync(
    _In_ PFEntityHandle contextHandle,
    _In_ const PFInventoryRedeemSteamInventoryItemsRequest* request,
    _In_ XAsyncBlock* async
) noexcept
{
    RETURN_HR_INVALIDARG_IF_NULL(request);

    return AsyncApiImpl(async, XASYNC_IDENTITY(PFInventoryRedeemSteamInventoryItemsAsync), [&](SharedPtr<GlobalState> state)
    {
        auto provider = MakeProvider(
            state->RunContext().DeriveOnQueue(async->queue),
            async,
            XASYNC_IDENTITY(PFInventoryRedeemSteamInventoryItemsAsync),
            std::bind(&InventoryAPI::RedeemSteamInventoryItems, Entity::Duplicate(contextHandle), *request, std::placeholders::_1)
        );
        return XAsyncProviderBase::Run(std::move(provider));
    });
}

PF_API PFInventoryRedeemSteamInventoryItemsGetResultSize(
    _In_ XAsyncBlock* async,
    _Out_ size_t* bufferSize
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryRedeemSteamInventoryItemsGetResultSize), [&]()
    {
        return XAsyncGetResultSize(async, bufferSize);
    });
}

PF_API PFInventoryRedeemSteamInventoryItemsGetResult(
    _In_ XAsyncBlock* async,
    _In_ size_t bufferSize,
    _Out_writes_bytes_to_(bufferSize, *bufferUsed) void* buffer,
    _Outptr_ PFInventoryRedeemSteamInventoryItemsResponse** result,
    _Out_opt_ size_t* bufferUsed
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryRedeemSteamInventoryItemsGetResult), [&]()
    {
        RETURN_HR_INVALIDARG_IF_NULL(result);
        *result = nullptr;

        RETURN_IF_FAILED(XAsyncGetResult(async, nullptr, bufferSize, buffer, bufferUsed));
        *result = static_cast<PFInventoryRedeemSteamInventoryItemsResponse*>(buffer);

        return S_OK;
    });
}
#endif

#if 0
PF_API PFInventoryRedeemXsollaInventoryItemsAsync(
    _In_ PFEntityHandle contextHandle,
    _In_ const PFInventoryRedeemXsollaInventoryItemsRequest* request,
    _In_ XAsyncBlock* async
) noexcept
{
    RETURN_HR_INVALIDARG_IF_NULL(request);

    return AsyncApiImpl(async, XASYNC_IDENTITY(PFInventoryRedeemXsollaInventoryItemsAsync), [&](SharedPtr<GlobalState> state)
    {
        auto provider = MakeProvider(
            state->RunContext().DeriveOnQueue(async->queue),
            async,
            XASYNC_IDENTITY(PFInventoryRedeemXsollaInventoryItemsAsync),
            std::bind(&InventoryAPI::RedeemXsollaInventoryItems, Entity::Duplicate(contextHandle), *request, std::placeholders::_1)
        );
        return XAsyncProviderBase::Run(std::move(provider));
    });
}

PF_API PFInventoryRedeemXsollaInventoryItemsGetResultSize(
    _In_ XAsyncBlock* async,
    _Out_ size_t* bufferSize
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryRedeemXsollaInventoryItemsGetResultSize), [&]()
    {
        return XAsyncGetResultSize(async, bufferSize);
    });
}

PF_API PFInventoryRedeemXsollaInventoryItemsGetResult(
    _In_ XAsyncBlock* async,
    _In_ size_t bufferSize,
    _Out_writes_bytes_to_(bufferSize, *bufferUsed) void* buffer,
    _Outptr_ PFInventoryRedeemXsollaInventoryItemsResponse** result,
    _Out_opt_ size_t* bufferUsed
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryRedeemXsollaInventoryItemsGetResult), [&]()
    {
        RETURN_HR_INVALIDARG_IF_NULL(result);
        *result = nullptr;

        RETURN_IF_FAILED(XAsyncGetResult(async, nullptr, bufferSize, buffer, bufferUsed));
        *result = static_cast<PFInventoryRedeemXsollaInventoryItemsResponse*>(buffer);

        return S_OK;
    });
}
#endif

PF_API PFInventorySubtractInventoryItemsAsync(
    _In_ PFEntityHandle contextHandle,
    _In_ const PFInventorySubtractInventoryItemsRequest* request,
    _In_ XAsyncBlock* async
) noexcept
{
    RETURN_HR_INVALIDARG_IF_NULL(request);

    return AsyncApiImpl(async, XASYNC_IDENTITY(PFInventorySubtractInventoryItemsAsync), [&](SharedPtr<GlobalState> state)
    {
        auto provider = MakeProvider(
            state->RunContext().DeriveOnQueue(async->queue),
            async,
            XASYNC_IDENTITY(PFInventorySubtractInventoryItemsAsync),
            std::bind(&InventoryAPI::SubtractInventoryItems, Entity::Duplicate(contextHandle), *request, std::placeholders::_1)
        );
        return XAsyncProviderBase::Run(std::move(provider));
    });
}

PF_API PFInventorySubtractInventoryItemsGetResultSize(
    _In_ XAsyncBlock* async,
    _Out_ size_t* bufferSize
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventorySubtractInventoryItemsGetResultSize), [&]()
    {
        return XAsyncGetResultSize(async, bufferSize);
    });
}

PF_API PFInventorySubtractInventoryItemsGetResult(
    _In_ XAsyncBlock* async,
    _In_ size_t bufferSize,
    _Out_writes_bytes_to_(bufferSize, *bufferUsed) void* buffer,
    _Outptr_ PFInventorySubtractInventoryItemsResponse** result,
    _Out_opt_ size_t* bufferUsed
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventorySubtractInventoryItemsGetResult), [&]()
    {
        RETURN_HR_INVALIDARG_IF_NULL(result);
        *result = nullptr;

        RETURN_IF_FAILED(XAsyncGetResult(async, nullptr, bufferSize, buffer, bufferUsed));
        *result = static_cast<PFInventorySubtractInventoryItemsResponse*>(buffer);

        return S_OK;
    });
}

PF_API PFInventoryTransferInventoryItemsAsync(
    _In_ PFEntityHandle contextHandle,
    _In_ const PFInventoryTransferInventoryItemsRequest* request,
    _In_ XAsyncBlock* async
) noexcept
{
    RETURN_HR_INVALIDARG_IF_NULL(request);

    return AsyncApiImpl(async, XASYNC_IDENTITY(PFInventoryTransferInventoryItemsAsync), [&](SharedPtr<GlobalState> state)
    {
        auto provider = MakeProvider(
            state->RunContext().DeriveOnQueue(async->queue),
            async,
            XASYNC_IDENTITY(PFInventoryTransferInventoryItemsAsync),
            std::bind(&InventoryAPI::TransferInventoryItems, Entity::Duplicate(contextHandle), *request, std::placeholders::_1)
        );
        return XAsyncProviderBase::Run(std::move(provider));
    });
}

PF_API PFInventoryTransferInventoryItemsGetResultSize(
    _In_ XAsyncBlock* async,
    _Out_ size_t* bufferSize
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryTransferInventoryItemsGetResultSize), [&]()
    {
        return XAsyncGetResultSize(async, bufferSize);
    });
}

PF_API PFInventoryTransferInventoryItemsGetResult(
    _In_ XAsyncBlock* async,
    _In_ size_t bufferSize,
    _Out_writes_bytes_to_(bufferSize, *bufferUsed) void* buffer,
    _Outptr_ PFInventoryTransferInventoryItemsResponse** result,
    _Out_opt_ size_t* bufferUsed
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryTransferInventoryItemsGetResult), [&]()
    {
        RETURN_HR_INVALIDARG_IF_NULL(result);
        *result = nullptr;

        RETURN_IF_FAILED(XAsyncGetResult(async, nullptr, bufferSize, buffer, bufferUsed));
        *result = static_cast<PFInventoryTransferInventoryItemsResponse*>(buffer);

        return S_OK;
    });
}

PF_API PFInventoryUpdateInventoryItemsAsync(
    _In_ PFEntityHandle contextHandle,
    _In_ const PFInventoryUpdateInventoryItemsRequest* request,
    _In_ XAsyncBlock* async
) noexcept
{
    RETURN_HR_INVALIDARG_IF_NULL(request);

    return AsyncApiImpl(async, XASYNC_IDENTITY(PFInventoryUpdateInventoryItemsAsync), [&](SharedPtr<GlobalState> state)
    {
        auto provider = MakeProvider(
            state->RunContext().DeriveOnQueue(async->queue),
            async,
            XASYNC_IDENTITY(PFInventoryUpdateInventoryItemsAsync),
            std::bind(&InventoryAPI::UpdateInventoryItems, Entity::Duplicate(contextHandle), *request, std::placeholders::_1)
        );
        return XAsyncProviderBase::Run(std::move(provider));
    });
}

PF_API PFInventoryUpdateInventoryItemsGetResultSize(
    _In_ XAsyncBlock* async,
    _Out_ size_t* bufferSize
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryUpdateInventoryItemsGetResultSize), [&]()
    {
        return XAsyncGetResultSize(async, bufferSize);
    });
}

PF_API PFInventoryUpdateInventoryItemsGetResult(
    _In_ XAsyncBlock* async,
    _In_ size_t bufferSize,
    _Out_writes_bytes_to_(bufferSize, *bufferUsed) void* buffer,
    _Outptr_ PFInventoryUpdateInventoryItemsResponse** result,
    _Out_opt_ size_t* bufferUsed
) noexcept
{
    return ResultApiImpl(XASYNC_IDENTITY(PFInventoryUpdateInventoryItemsGetResult), [&]()
    {
        RETURN_HR_INVALIDARG_IF_NULL(result);
        *result = nullptr;

        RETURN_IF_FAILED(XAsyncGetResult(async, nullptr, bufferSize, buffer, bufferUsed));
        *result = static_cast<PFInventoryUpdateInventoryItemsResponse*>(buffer);

        return S_OK;
    });
}

}