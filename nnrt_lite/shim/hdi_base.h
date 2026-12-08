/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/* L1 stand-in for the HDI base header. The upstream header selects RefBase on
 * non-LiteOS targets; the small system has no refbase. The generated V2.1
 * headers only need the base class and the descriptor macro. */

#ifndef HDI_BASE_INTERFACE_LITE_H
#define HDI_BASE_INTERFACE_LITE_H

#include <memory>
#include <string>

namespace OHOS {
namespace HDI {
class HdiBase {
public:
    HdiBase() = default;
    virtual ~HdiBase() = default;
};

#define DECLARE_HDI_DESCRIPTOR(DESCRIPTOR)                             \
    const static inline std::u16string metaDescriptor_ = {DESCRIPTOR}; \
    const static inline std::u16string &GetDescriptor()                \
    {                                                                  \
        return metaDescriptor_;                                        \
    }
} // namespace HDI
} // namespace OHOS

#endif // HDI_BASE_INTERFACE_LITE_H
