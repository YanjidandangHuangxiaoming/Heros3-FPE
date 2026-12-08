#include "PictureCtrl.h"

#pragma comment(lib, "gdiplus.lib")

BEGIN_MESSAGE_MAP(CPictureCtrl, CStatic)
    ON_WM_PAINT()
    ON_WM_ERASEBKGND()
    ON_WM_DESTROY()
END_MESSAGE_MAP()

void CPictureCtrl::OnDestroy() {
    Clear();
    CStatic::OnDestroy();
}

void CPictureCtrl::Clear() {
    m_image.reset();
    if (m_pStream) {
        m_pStream->Release();
        m_pStream = nullptr;
    }
    if (m_hMem) {
        ::GlobalFree(m_hMem);
        m_hMem = nullptr;
    }
    if (GetSafeHwnd()) Invalidate(TRUE);
}

bool CPictureCtrl::LoadFromResource(const wchar_t* resName, const wchar_t* resType) {
    Clear();
    if (!resName || !*resName) return false;

    HINSTANCE hInst = AfxGetResourceHandle();
    HRSRC hRes = ::FindResourceW(hInst, resName, resType);
    if (!hRes) return false;

    DWORD sz = ::SizeofResource(hInst, hRes);
    HGLOBAL hResData = ::LoadResource(hInst, hRes);
    if (!hResData || sz == 0) return false;

    void* pData = ::LockResource(hResData);
    if (!pData) return false;

    m_hMem = ::GlobalAlloc(GMEM_MOVEABLE, sz);
    if (!m_hMem) return false;

    void* pDst = ::GlobalLock(m_hMem);
    if (!pDst) {
        ::GlobalFree(m_hMem);
        m_hMem = nullptr;
        return false;
    }
    memcpy(pDst, pData, sz);
    ::GlobalUnlock(m_hMem);

    if (FAILED(::CreateStreamOnHGlobal(m_hMem, FALSE, &m_pStream))) {
        ::GlobalFree(m_hMem);
        m_hMem = nullptr;
        return false;
    }

    m_image.reset(Gdiplus::Image::FromStream(m_pStream));
    if (!m_image || m_image->GetLastStatus() != Gdiplus::Ok) {
        Clear();
        return false;
    }

    if (GetSafeHwnd()) Invalidate(FALSE);
    return true;
}

void CPictureCtrl::SetSelected(bool sel) {
    m_selected = sel;
    if (GetSafeHwnd()) Invalidate(FALSE);
}

bool CPictureCtrl::LoadBitmapResource(const wchar_t* resName) {
    Clear();
    if (!resName || !*resName) return false;
    HINSTANCE hInst = AfxGetResourceHandle();
    HBITMAP hBmp = ::LoadBitmapW(hInst, resName);
    if (!hBmp) return false;
    m_image.reset(Gdiplus::Bitmap::FromHBITMAP(hBmp, nullptr));
    ::DeleteObject(hBmp);
    if (!m_image || m_image->GetLastStatus() != Gdiplus::Ok) {
        Clear();
        return false;
    }
    if (GetSafeHwnd()) Invalidate(FALSE);
    return true;
}

BOOL CPictureCtrl::OnEraseBkgnd(CDC* pDC) {
    if (m_image) return TRUE;
    return CStatic::OnEraseBkgnd(pDC);
}

void CPictureCtrl::OnPaint() {
    CPaintDC dc(this);
    CRect rc;
    GetClientRect(&rc);

    if (!m_image) {
        dc.FillSolidRect(&rc, ::GetSysColor(COLOR_BTNFACE));
        return;
    }

    Gdiplus::Graphics g(dc.GetSafeHdc());
    g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
    g.DrawImage(m_image.get(), 0, 0, rc.Width(), rc.Height());

    if (m_selected) {
        Gdiplus::Pen pen(Gdiplus::Color(255, 220, 40, 40), 2.0f);
        g.DrawRectangle(&pen, 1, 1, rc.Width() - 3, rc.Height() - 3);
    }
}
