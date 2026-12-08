#pragma once
#include <afxwin.h>
#include <gdiplus.h>
#include <memory>
#include <string>

class CPictureCtrl : public CStatic {
public:
    CPictureCtrl() = default;
    ~CPictureCtrl() override = default;

    bool LoadFromResource(const wchar_t* resName, const wchar_t* resType = L"JPEG");
    bool LoadBitmapResource(const wchar_t* resName);
    void SetSelected(bool sel);
    void Clear();

protected:
    afx_msg void OnPaint();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnDestroy();
    DECLARE_MESSAGE_MAP()

private:
    std::unique_ptr<Gdiplus::Image> m_image;
    HGLOBAL m_hMem = nullptr;
    IStream* m_pStream = nullptr;
    bool m_selected = false;
};
