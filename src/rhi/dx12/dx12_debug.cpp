#include "gran/rhi/dx12/internal/dx12_internal.hpp"
#include "gran/core/i18n.hpp"

#include <vector>

namespace gran::rhi::dx12
{
    namespace
    {
        // Ошибки, а в строгом прогоне также предупреждения.
        // Report errors and, in strict runs, warnings.
        std::string readMessage(ID3D12InfoQueue* queue, UINT64 index, bool strict)
        {
            SIZE_T length = 0;

            if (FAILED(queue->GetMessage(index, nullptr, &length)) || length < sizeof(D3D12_MESSAGE))
                return std::string();
            std::vector<unsigned char> storage(length);
            D3D12_MESSAGE* message = reinterpret_cast<D3D12_MESSAGE*>(storage.data());
            if (FAILED(queue->GetMessage(index, message, &length)))
                return std::string();
            if (message->Severity > D3D12_MESSAGE_SEVERITY_ERROR
                && !(message->Severity == D3D12_MESSAGE_SEVERITY_WARNING && strict))
                return std::string();
            return i18n::format(i18n::Message::GPU_DEBUG_MESSAGE, {"D3D12", message->pDescription});
        }
    }

    // Очередь очищается после чтения / Clear the debug queue after reading.
    std::vector<std::string> drainDebugMessages(ID3D12Device* device, bool strict)
    {
        ComRef<ID3D12InfoQueue> queue;
        std::vector<std::string> messages;

        const auto hr = device->QueryInterface(__uuidof(ID3D12InfoQueue), reinterpret_cast<void**>(queue.put()));
        if (strict) GRAN_CHECK_HR(hr);
        if (FAILED(hr))
            return messages;
        UINT64 count = queue->GetNumStoredMessages();
        for (UINT64 index = 0; index < count; ++index)
        {
            std::string text = readMessage(queue.get(), index, strict);
            if (!text.empty())
                messages.push_back(text);
        }
        queue->ClearStoredMessages();
        return messages;
    }
}
