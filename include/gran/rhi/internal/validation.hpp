#ifndef GRAN_RHI_INTERNAL_VALIDATION_HPP
#define GRAN_RHI_INTERNAL_VALIDATION_HPP

namespace gran::rhi
{
    // Строгая проверка отладочных слоёв в тестовом процессе / Require working validation layers in a test process.
    bool requireGpuValidation() noexcept;
}

#endif
