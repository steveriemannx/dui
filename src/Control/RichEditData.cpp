#include "dui/Control/RichEditData.h"
#include "dui/Utils/PerformanceUtil.h"
#include <unordered_set>
#include <algorithm>

namespace ui
{
RichEditData::RichEditData(IRichTextData* pRichTextData):
    m_pRichText(pRichTextData),
    m_hAlignType(HorAlignType::kAlignLeft),
    m_vAlignType(VerAlignType::kAlignTop),
    m_bSingleLineMode(true),
    m_pRender(nullptr),
    m_pRenderFactory(nullptr),
    m_bCacheDirty(true),
    m_bLastUndoCanMerge(false),
    m_nUndoLimit(64),
    m_bTextRectYOffsetUpdated(false),
    m_bTextRectXOffsetUpdated(false)
{
    ASSERT(pRichTextData != nullptr);

}

RichEditData::~RichEditData()
{
}

void RichEditData::SetRender(IRender* pRender)
{
    m_pRender = pRender;
}

void RichEditData::SetRenderFactory(IRenderFactory* pRenderFactory)
{
    m_pRenderFactory = pRenderFactory;
}

void RichEditData::SetTextDrawRect(const UiRect& rcTextDrawRect, bool bCheckDirty)
{
    if (m_rcTextDrawRect != rcTextDrawRect) {
        //When the width changes, character coordinates need to be recalculated
        if (bCheckDirty && (m_rcTextDrawRect.Width() != rcTextDrawRect.Width())) {
            SetCacheDirty(true);
        }
        m_rcTextDrawRect = rcTextDrawRect;
    }
}

void RichEditData::SetScrollOffset(const UiSize& szScrollOffset)
{
    //When the scroll bar position changes, no recalculation is needed
    m_szScrollOffset = szScrollOffset;
}

void RichEditData::SetTextHAlignType(HorAlignType hAlignType)
{
    if (m_hAlignType != hAlignType) {
        m_hAlignType = hAlignType;
        SetCacheDirty(true);
    }
}

HorAlignType RichEditData::GetHAlignType() const
{
    return m_hAlignType;
}

void RichEditData::SetTextVAlignType(VerAlignType vAlignType)
{
    if (m_vAlignType != vAlignType) {
        m_vAlignType = vAlignType;
        SetCacheDirty(true);
    }
}

VerAlignType RichEditData::GetVAlignType() const
{
    return m_vAlignType;
}

void RichEditData::UnionRect(UiRect& rect, const UiRect& r) const
{
    if ((r.left >= r.right) && (r.top >= r.bottom)) {
        //r is an empty rectangle
        return;
    }
    if ((rect.left >= rect.right) && (rect.top >= rect.bottom)) {
        //This is an empty rectangle
        rect = r;
    }
    else {
        //Merge rectangles horizontally and vertically separately
        if (r.right > r.left) {
            if (rect.right > rect.left) {
                //Neither is empty
                rect.left = (std::min)(rect.left, r.left);
                rect.top = (std::min)(rect.top, r.top);
            }
            else {
                //This is empty
                rect.left = r.left;
                rect.top  = r.top;
            }
        }
        if (r.bottom > r.top) {
            if (rect.bottom > rect.top) {
                //Neither is empty
                rect.right = (std::max)(rect.right, r.right);
                rect.bottom = (std::max)(rect.bottom, r.bottom);
            }
            else {
                //This is empty
                rect.right = r.right;
                rect.bottom = r.bottom;
            }
        }
    }
}

void RichEditData::UnionRectF(UiRectF& rect, const UiRectF& r) const
{
    if ((r.left >= r.right) && (r.top >= r.bottom)) {
        //r is an empty rectangle
        return;
    }
    if ((rect.left >= rect.right) && (rect.top >= rect.bottom)) {
        //This is an empty rectangle
        rect = r;
    }
    else {
        //Merge rectangles horizontally and vertically separately
        if (r.right > r.left) {
            if (rect.right > rect.left) {
                //Neither is empty
                rect.left = (std::min)(rect.left, r.left);
                rect.top = (std::min)(rect.top, r.top);
            }
            else {
                //This is empty
                rect.left = r.left;
                rect.top = r.top;
            }
        }
        if (r.bottom > r.top) {
            if (rect.bottom > rect.top) {
                //Neither is empty
                rect.right = (std::max)(rect.right, r.right);
                rect.bottom = (std::max)(rect.bottom, r.bottom);
            }
            else {
                //This is empty
                rect.right = r.right;
                rect.bottom = r.bottom;
            }
        }
    }
}

UiRect RichEditData::EstimateTextDisplayBounds(const UiRect& rcAvailable)
{
    UiRect rect;
    ASSERT(m_pRender != nullptr);
    if (m_pRender == nullptr) {
        return rect;
    }
    ASSERT(m_pRenderFactory != nullptr);
    if (m_pRenderFactory == nullptr) {
        return rect;
    }
    ASSERT(m_pRichText != nullptr);
    if (m_pRichText == nullptr) {
        return rect;
    }

    UiRect rcDrawRect = m_pRichText->GetRichTextDrawRect();
    if (rcAvailable.Width() == rcDrawRect.Width()) {
        //Check and calculate character positions
        CheckCalcTextRects();
        rect = GetTextRect();
    }
    else {
        //Re-estimate
        std::vector<std::wstring_view> textView;
        GetTextView(textView);
        if (!textView.empty()) {
            bool bFirst = true;
            RichTextDataList richTextDataList;
            if (m_pRichText->GetRichTextForDraw(textView, richTextDataList)) {
                std::vector<std::vector<UiRect>> richTextRects;
                m_pRender->MeasureRichText(rcAvailable, UiSize(), richTextDataList, nullptr, nullptr, &richTextRects);
                for (const std::vector<UiRect>& data : richTextRects) {
                    for (const UiRect& textRect : data) {
                        if (bFirst) {
                            //First
                            rect = textRect;
                            bFirst = false;
                        }
                        else {
                            UnionRect(rect, textRect);
                        }                        
                    }
                }
            }
        }
    }
    return rect;
}

void RichEditData::CalcCacheTextRects(UiRect& rcTextRect) const
{
    rcTextRect.Clear();
    UiRectF rowRects;
    bool bFirst = true;
    for (const RichTextLineInfoPtr& pLineInfo : m_lineTextInfo) {
        ASSERT(pLineInfo != nullptr);
        const size_t nRowCount = pLineInfo->m_rowInfo.size();
        for (size_t nRow = 0; nRow < nRowCount; ++nRow) {
            const UiRectF& rowRect = pLineInfo->m_rowInfo[nRow].m_rowRect;
            if (bFirst) {
                rowRects = rowRect;
                bFirst = false;
            }
            else {
                UnionRectF(rowRects, rowRect);
            }
        }
    }
    rcTextRect.left = (int32_t)rowRects.left;
    rcTextRect.right = (int32_t)(ui::CEILF(rowRects.right));
    rcTextRect.top = (int32_t)rowRects.top;
    rcTextRect.bottom = (int32_t)(ui::CEILF(rowRects.bottom));
}

void RichEditData::UpdateRowTextOffsetY(RichTextLineInfoList& lineTextInfo, int32_t nOffsetY) const
{
    float fRowHeight = 0;
    float fLastRowBottom = 0;    
    bool bFirstRow = true;
    for (RichTextLineInfoPtr& pLineInfo : lineTextInfo) {
        ASSERT(pLineInfo != nullptr);
        const size_t nRowCount = pLineInfo->m_rowInfo.size();
        for (size_t nRow = 0; nRow < nRowCount; ++nRow) {
            UiRectF& rowRect = pLineInfo->m_rowInfo[nRow].m_rowRect;
            if (bFirstRow) {
                //First line
                fRowHeight = rowRect.Height();
                rowRect.top = (float)nOffsetY;
                rowRect.bottom = rowRect.top + fRowHeight;
                fLastRowBottom = rowRect.bottom;
                bFirstRow = false;
            }
            else {
                fRowHeight = rowRect.Height();
                rowRect.top = fLastRowBottom;
                rowRect.bottom = rowRect.top + fRowHeight;
                fLastRowBottom = rowRect.bottom;
            }
        }
    }
}

void RichEditData::UpdateRowTextOffsetX(RichTextLineInfoList& lineTextInfo, HorAlignType hAlignType, std::vector<int32_t>& rowXOffset, bool& bTextRectXOffsetUpdated) const
{
    rowXOffset.clear();
    if (!bTextRectXOffsetUpdated && (hAlignType == HorAlignType::kAlignLeft)) {
        //No update needed
        return;
    }
    bTextRectXOffsetUpdated = false;
    const int32_t nDrawRectWidth = m_rcTextDrawRect.Width();//Total rectangle width
    for (RichTextLineInfoPtr& pLineInfo : lineTextInfo) {
        ASSERT(pLineInfo != nullptr);
        const size_t nRowCount = pLineInfo->m_rowInfo.size();
        for (size_t nRow = 0; nRow < nRowCount; ++nRow) {
            RichTextRowInfo& rowInfo = pLineInfo->m_rowInfo[nRow];
            UiRectF& rowRect = rowInfo.m_rowRect;
            if (rowInfo.m_xOffset > 0) {
                //Restore
                rowRect.Offset(-(float)rowInfo.m_xOffset, 0.0f);
                rowInfo.m_xOffset = 0;
            }
            if (rowRect.Width() < nDrawRectWidth) {
                if (hAlignType == HorAlignType::kAlignCenter) {
                    //Center-aligned
                    float diff = nDrawRectWidth - rowRect.Width();
                    rowInfo.m_xOffset = (int32_t)(diff / 2);
                    if (rowInfo.m_xOffset > 0) {
                        rowRect.Offset((float)rowInfo.m_xOffset, 0.0f);
                        bTextRectXOffsetUpdated = true;
                    }
                }
                else if (hAlignType == HorAlignType::kAlignRight) {
                    //Right-aligned
                    float diff = nDrawRectWidth - rowRect.Width();
                    rowInfo.m_xOffset = (int32_t)diff;
                    if (rowInfo.m_xOffset > 0) {
                        rowRect.Offset((float)rowInfo.m_xOffset, 0.0f);
                        bTextRectXOffsetUpdated = true;
                    }
                }
            }
            ASSERT(rowInfo.m_xOffset >= 0);
            rowXOffset.push_back(rowInfo.m_xOffset);
        }
    }
    if (!bTextRectXOffsetUpdated) {
        std::vector<int32_t> temp;
        rowXOffset.swap(temp);
    }
}

int32_t RichEditData::GetTextRectOfssetY() const
{
    int32_t yOffset = 0;
    if (m_rcTextRect.Height() < m_rcTextDrawRect.Height()) {
        VerAlignType vAlignType = GetVAlignType();
        if (vAlignType == VerAlignType::kAlignCenter) {
            //Center-aligned
            int32_t nDiff = m_rcTextDrawRect.Height() - m_rcTextRect.Height();
            yOffset = nDiff / 2;
        }
        else if (vAlignType == VerAlignType::kAlignBottom) {
            //Bottom-aligned
            int32_t nDiff = m_rcTextDrawRect.Height() - m_rcTextRect.Height();
            yOffset = nDiff;
        }
    }    
    return yOffset;
}

const std::vector<int32_t>& RichEditData::GetTextRowXOffset() const
{
    return m_rowXOffset;
}

const UiRect& RichEditData::GetTextRect() const
{
    return m_rcTextRect;
}

void RichEditData::CheckCalcTextRects()
{
    SetTextDrawRect(m_pRichText->GetRichTextDrawRect(), true);
    if (m_bCacheDirty) {
        CalcTextRectsFull();
        SetCacheDirty(false);
        m_pRichText->OnTextRectsChanged();
    }
}

void RichEditData::CalcTextRectsFull()
{
    PerformanceUtil statPerformance("RichEditData::CalcTextRectsFull");
    //Clear cached data for all lines
    RemoveEmptyLine(m_lineTextInfo);
    for (RichTextLineInfoPtr& pLineInfo : m_lineTextInfo) {
        ASSERT(pLineInfo != nullptr);
        pLineInfo->m_rowInfo.clear();
    }
    m_rcTextRect.Clear();

    ASSERT(m_pRender != nullptr);
    if (m_pRender == nullptr) {
        return;
    }
    ASSERT(m_pRenderFactory != nullptr);
    if (m_pRenderFactory == nullptr) {
        return;
    }
    ASSERT(m_pRichText != nullptr);
    if (m_pRichText == nullptr) {
        return;
    }

    std::vector<std::wstring_view> textView;
    GetTextView(textView);
    if (textView.empty()) {
        return;
    }

    size_t nTextLen = 0;
    for (const std::wstring_view& text : textView) {
        nTextLen += text.size();
    }
    if (nTextLen == 0) {
        return;
    }

    UiRect rcDrawText = m_pRichText->GetRichTextDrawRect();
    if (rcDrawText.IsEmpty()) {
        std::vector<int32_t> temp;
        m_rowXOffset.swap(temp);
        m_bTextRectXOffsetUpdated = false;
        m_bTextRectYOffsetUpdated = false;
        ClearDrawRichTextCache();
        m_lineRowBeginIndex.clear();
        m_lineTop.clear();
        return;
    }
    //During estimation, the scroll bar position is always (0,0)
    UiSize szScrollOffset;
    RichTextLineInfoParam lineInfoParam;
    lineInfoParam.m_nStartLineIndex = 0;
    lineInfoParam.m_nStartRowIndex = 0;
    lineInfoParam.m_pLineInfoList = &m_lineTextInfo;

    //Draw all data and clear line data information
    RichTextDataList richTextDataList;
    m_pRichText->GetRichTextForDraw(textView, richTextDataList);
    if (richTextDataList.IsEmpty()) {
        return;
    }
    m_spDrawRichTextCache.reset();
    if (m_pRichText->IsTextPasswordMode()) {
        //In password mode, do not use the draw cache
        ASSERT(richTextDataList.Size() == 1);
        if (richTextDataList.Size() == 1) {
            RichTextData& richTextData = richTextDataList[0];
            std::wstring text = GetText();
            m_pRichText->ReplacePasswordChar(text);
            ASSERT(!text.empty());
            richTextData.m_textView = text;
            m_pRender->MeasureRichText(rcDrawText, szScrollOffset, richTextDataList, &lineInfoParam, nullptr, nullptr);
            richTextData.m_textView = std::wstring_view();
        }
        else {
            m_pRender->MeasureRichText(rcDrawText, szScrollOffset, richTextDataList, &lineInfoParam, nullptr, nullptr);
        }
    }
    else {
        //Full layout does not build the draw cache: the draw cache is built lazily by visible area (see RichEdit2::Paint)
        m_pRender->MeasureRichText(rcDrawText, szScrollOffset, richTextDataList, &lineInfoParam, nullptr, nullptr);
    }    
    SetTextDrawRect(rcDrawText, false);
    CalcCacheTextRects(m_rcTextRect);

    m_bTextRectYOffsetUpdated = false;    
    int32_t nOffsetY = GetTextRectOfssetY();
    if (nOffsetY > 0) {
        UpdateRowTextOffsetY(m_lineTextInfo, nOffsetY);
        m_bTextRectYOffsetUpdated = true;
    }

    UpdateRowTextOffsetX(m_lineTextInfo, GetHAlignType(), m_rowXOffset, m_bTextRectXOffsetUpdated);

    //Check and insert empty lines as needed
    AppendEmptyLine(m_lineTextInfo);

    //Update physical line index data (line number range and line top coordinates) for lazy draw cache construction by visible area
    UpdateLineIndexData(0);
}

void RichEditData::AppendEmptyLine(RichTextLineInfoList& lineTextInfo) const
{
    if (IsSingleLineMode() || m_pRichText->IsTextPasswordMode() || m_pRichText->IsTextReadOnlyMode() || m_pRichText->IsTextDisabledMode()) {
        //Only in multi-line edit mode are empty lines inserted
        return;
    }
    if (lineTextInfo.size() >= 1) {
        RichTextLineInfoPtr pLastLine = lineTextInfo[lineTextInfo.size() - 1];
        if ((pLastLine != nullptr) && (pLastLine->m_nLineTextLen > 0) && (pLastLine->m_lineText.data()[pLastLine->m_nLineTextLen - 1] == '\n')) {
            //The last character of the last line is a newline, so an empty line needs to be inserted
            RichTextLineInfoPtr spNewTextLineInfo = make_share_ptr<RichTextLineInfo>();
            spNewTextLineInfo->m_nLineTextLen = 0;
            lineTextInfo.push_back(spNewTextLineInfo);
        }
    }
    if (lineTextInfo.size() >= 2) {
        RichTextLineInfoPtr pLastLine = lineTextInfo[lineTextInfo.size() - 1];
        RichTextLineInfoPtr pPreLine = lineTextInfo[lineTextInfo.size() - 2];
        if ((pLastLine != nullptr) && (pLastLine->m_nLineTextLen == 0) &&
            (pPreLine != nullptr) && !pPreLine->m_rowInfo.empty()) {
            pLastLine->m_rowInfo.clear();
            pLastLine->m_rowInfo.push_back(RichTextRowInfo());
            pLastLine->m_rowInfo[0].m_xOffset = pPreLine->m_rowInfo[0].m_xOffset;
            pLastLine->m_rowInfo[0].m_rowRect = pPreLine->m_rowInfo[0].m_rowRect;
            pLastLine->m_rowInfo[0].m_rowRect.Offset(0, pPreLine->m_rowInfo[0].m_rowRect.Height()); //Height is the same as the previous line
            pLastLine->m_rowInfo[0].m_rowRect.right = pLastLine->m_rowInfo[0].m_rowRect.left + m_pRichText->GetTextCaretWidth(); //Width is the same as the caret width
            pLastLine->m_rowInfo[0].m_charInfo.PushBack(0.0f, 0.0f, 0);

            //Recalculate m_xOffset and left according to the alignment
            HorAlignType hAlignType = m_hAlignType;
            const int32_t nDrawRectWidth = m_rcTextDrawRect.Width();//Total rectangle width
            RichTextRowInfo& rowInfo = pLastLine->m_rowInfo[0];
            UiRectF& rowRect = rowInfo.m_rowRect;
            if (rowInfo.m_xOffset > 0) {
                //Restore
                rowRect.Offset(-(float)rowInfo.m_xOffset, 0.0f);
                rowInfo.m_xOffset = 0;
            }
            if (rowRect.Width() < nDrawRectWidth) {
                if (hAlignType == HorAlignType::kAlignCenter) {
                    //Center-aligned
                    float diff = nDrawRectWidth - rowRect.Width();
                    rowInfo.m_xOffset = (int32_t)(diff / 2);
                    if (rowInfo.m_xOffset > 0) {
                        rowRect.Offset((float)rowInfo.m_xOffset, 0.0f);
                    }
                }
                else if (hAlignType == HorAlignType::kAlignRight) {
                    //Right-aligned
                    float diff = nDrawRectWidth - rowRect.Width();
                    rowInfo.m_xOffset = (int32_t)diff;
                    if (rowInfo.m_xOffset > 0) {
                        rowRect.Offset((float)rowInfo.m_xOffset, 0.0f);
                    }
                }
            }
            ASSERT(rowInfo.m_xOffset >= 0);
        }
    }
}

void RichEditData::RemoveEmptyLine(RichTextLineInfoList& lineTextInfo) const
{
    if (lineTextInfo.size() >= 2) {
        RichTextLineInfoPtr pPreLine = lineTextInfo[lineTextInfo.size() - 2];
        if ((pPreLine != nullptr) && (pPreLine->m_nLineTextLen > 0) && (pPreLine->m_lineText.data()[pPreLine->m_nLineTextLen - 1] == '\n')) {
            //The last character of the last line is a newline, so the trailing empty line needs to be removed
            RichTextLineInfoPtr pLastLine = lineTextInfo[lineTextInfo.size() - 1];
            if ((pLastLine != nullptr) && (pLastLine->m_nLineTextLen == 0)) {
                lineTextInfo.pop_back();
            }
        }
    }
}

void RichEditData::CheckLineTextData(const RichTextLineInfoList& lineTextInfo, size_t nIndex) const
{
    ASSERT(nIndex < lineTextInfo.size());
    if (nIndex >= lineTextInfo.size()) {
        return;
    }
    const RichTextLineInfoPtr& spLineInfo = lineTextInfo[nIndex];
    ASSERT(spLineInfo != nullptr);
    if (spLineInfo == nullptr) {
        return;
    }
    ASSERT((spLineInfo->m_nLineTextLen > 0) || (nIndex == (lineTextInfo.size() - 1))); //Only the last line is allowed to be empty
    if ((spLineInfo->m_nLineTextLen == 0) && (nIndex == (lineTextInfo.size() - 1))) {
        ASSERT(lineTextInfo.size() > 1);
        if (lineTextInfo.size() > 1) {
            const RichTextLineInfoPtr& spPreLineInfo = lineTextInfo[nIndex - 1];
            ASSERT(spPreLineInfo != nullptr);
            if (spPreLineInfo != nullptr) {
                ASSERT((spPreLineInfo->m_nLineTextLen > 0));
                ASSERT((spPreLineInfo->m_lineText.data()[spPreLineInfo->m_nLineTextLen - 1] == '\n'));
            }            
        }
    }
}

void RichEditData::CalcTextRectsPart(size_t nStartLine,
                                     const std::vector<size_t>& modifiedLines,
                                     const std::vector<size_t>& deletedLines)
{
    PerformanceUtil statPerformance("RichEditData::CalcTextRectsPart");
    ASSERT(!m_pRichText->IsTextPasswordMode());//This function should not be used in password mode
    if (nStartLine != (size_t)-1) {
        ASSERT(!modifiedLines.empty() || !deletedLines.empty());
        if (!modifiedLines.empty()) {
            ASSERT(modifiedLines[0] == nStartLine);
            if (modifiedLines[0] != nStartLine) {
                nStartLine = (size_t)-1;
            }
        }
        else if (!deletedLines.empty()) {
            ASSERT(deletedLines[0] == nStartLine);
            if (deletedLines[0] != nStartLine) {
                nStartLine = (size_t)-1;
            }
        }
    }
    ASSERT(nStartLine != (size_t)-1);
    ASSERT(nStartLine <= m_lineTextInfo.size());
    if (nStartLine > m_lineTextInfo.size()) {
        return;
    }
    if (nStartLine == m_lineTextInfo.size()) {
        //Case of deleting the last line
        ASSERT(modifiedLines.empty());
    }

    //Draw changed data and clear related line data information
    if (!modifiedLines.empty()) {
        //Modified lines
        size_t nLineIndex = 0;
        const size_t nCount = modifiedLines.size();
        for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
            nLineIndex = modifiedLines[nIndex];
            ASSERT(nLineIndex < m_lineTextInfo.size());
            if (nLineIndex < m_lineTextInfo.size()) {
                RichTextLineInfoPtr& pLineInfo = m_lineTextInfo[nLineIndex];
                ASSERT(pLineInfo != nullptr);
                pLineInfo->m_rowInfo.clear();
            }
            else {
                //Encountered a data error
                return;
            }
        }
    }

    ASSERT(m_pRender != nullptr);
    if (m_pRender == nullptr) {
        return;
    }
    ASSERT(m_pRenderFactory != nullptr);
    if (m_pRenderFactory == nullptr) {
        return;
    }
    ASSERT(m_pRichText != nullptr);
    if (m_pRichText == nullptr) {
        return;
    }

    std::vector<std::wstring_view> textView;
    GetTextView(textView);
    if (textView.empty()) {
        return;
    }

    size_t nTextLen = 0;
    for (const std::wstring_view& text : textView) {
        nTextLen += text.size();
    }
    if (nTextLen == 0) {
        return;
    }

    UiRect rcDrawText = m_pRichText->GetRichTextDrawRect();
    if (rcDrawText.IsEmpty()) {
        std::vector<int32_t> temp;
        m_rowXOffset.swap(temp);
        m_bTextRectXOffsetUpdated = false;
        m_bTextRectYOffsetUpdated = false;
        ClearDrawRichTextCache();
        m_lineRowBeginIndex.clear();
        m_lineTop.clear();
        return;
    }

    //During estimation, the scroll bar position is always (0,0)
    UiSize szScrollOffset;
    RichTextLineInfoParam lineInfoParam;
    lineInfoParam.m_nStartLineIndex = (uint32_t)nStartLine;
    lineInfoParam.m_nStartRowIndex = 0;
    lineInfoParam.m_pLineInfoList = &m_lineTextInfo;
    if (nStartLine > 0) {
        //Calculate the starting logical line number
        for (size_t nLine = 0; nLine < nStartLine; ++nLine) {
            const RichTextLineInfo& lineInfo = *m_lineTextInfo[nLine];
            lineInfoParam.m_nStartRowIndex += (uint32_t)lineInfo.m_rowInfo.size();
        }
    }

    //Draw cache handling after incremental layout:
    //The draw cache is built lazily by visible area and covers only some physical lines; when modified/deleted lines are all after the cache coverage,
    //the line content, line numbers and line positions in the cache are unaffected and can be reused (avoiding rebuilding about 3 screens of cache on every input);
    //otherwise discard the cache and let RichEdit2::Paint lazily rebuild it for the new visible area.
    if ((m_spDrawRichTextCache == nullptr) || (nStartLine < (m_nDrawCacheFirstLine + m_nDrawCacheLineCount))) {
        ClearDrawRichTextCache();
    }

    if (!modifiedLines.empty()) {
        //Modified lines: recalculate line data
        RichTextDataList richTextDataListModified;
        m_pRichText->GetRichTextForDraw(textView, richTextDataListModified, nStartLine, modifiedLines);
        if (richTextDataListModified.IsEmpty()) {
            return;
        }
        m_pRender->MeasureRichText(rcDrawText, szScrollOffset, richTextDataListModified, &lineInfoParam, nullptr, nullptr);
    }

    //After drawing, line height data after incremental drawing
    if (nStartLine < m_lineTextInfo.size()) {
        UpdateRowInfo(nStartLine);
    }    
    if (m_bTextRectYOffsetUpdated) {
        UpdateRowTextOffsetY(m_lineTextInfo, 0);
    }
    UpdateRowTextOffsetX(m_lineTextInfo, HorAlignType::kAlignLeft, m_rowXOffset, m_bTextRectXOffsetUpdated);
    
    CalcCacheTextRects(m_rcTextRect);

    m_bTextRectYOffsetUpdated = false;
    const int32_t nOffsetY = GetTextRectOfssetY();
    if (nOffsetY > 0) {
        UpdateRowTextOffsetY(m_lineTextInfo, nOffsetY);
        m_bTextRectYOffsetUpdated = true;
    }
    UpdateRowTextOffsetX(m_lineTextInfo, GetHAlignType(), m_rowXOffset, m_bTextRectXOffsetUpdated);

    //Update physical line index data (starting from the changed line; line numbers and line top coordinates of subsequent lines may change)
    UpdateLineIndexData(nStartLine);

#ifdef _DEBUG
    //Consistency check between incremental layout results and full layout: expensive (equivalent to another full layout),
    //disabled by default; define DUI_RICHEDIT_DEBUG_FULL_LAYOUT_CHECK to enable it when troubleshooting incremental layout issues
    #ifdef DUI_RICHEDIT_DEBUG_FULL_LAYOUT_CHECK
    //Compare whether it matches full drawing
    if (nStartLine != (size_t)-1) {
        std::vector<std::wstring_view> textView2;
        RichTextLineInfoList lineTextInfoList;
        for (const RichTextLineInfoPtr& pLineInfo : m_lineTextInfo) {
            ASSERT(pLineInfo != nullptr);
            if (pLineInfo->m_nLineTextLen == 0) {
                continue;
            }
            RichTextLineInfoPtr spLineInfo = make_share_ptr<RichTextLineInfo>();
            spLineInfo->m_nLineTextLen = pLineInfo->m_nLineTextLen;
            spLineInfo->m_lineText = pLineInfo->m_lineText;
            textView2.push_back(spLineInfo->GetLineTextView());
            lineTextInfoList.push_back(spLineInfo);
        }
        RichTextDataList richTextDataList2;
        m_pRichText->GetRichTextForDraw(textView2, richTextDataList2);

        std::shared_ptr<DrawRichTextCache> spDrawRichTextCacheNew;

        RichTextLineInfoParam lineInfoParam2;
        lineInfoParam2.m_pLineInfoList = &lineTextInfoList;
        lineInfoParam2.m_nStartLineIndex = 0;
        lineInfoParam2.m_nStartRowIndex = 0;
        m_pRender->MeasureRichText(rcDrawText, szScrollOffset, richTextDataList2, &lineInfoParam2, &spDrawRichTextCacheNew, nullptr);

        if (nOffsetY > 0) {
            UpdateRowTextOffsetY(lineTextInfoList, nOffsetY);
        }

        std::vector<int32_t> rowXOffset;
        bool bTextRectXOffsetUpdated = false;
        UpdateRowTextOffsetX(lineTextInfoList, GetHAlignType(), rowXOffset, bTextRectXOffsetUpdated);

        //Compare data consistency; incremental drawing results should match full drawing results
        ASSERT(lineTextInfoList.size() == m_lineTextInfo.size());
        const size_t nDataCount = lineTextInfoList.size();
        for (size_t nDataIndex = 0; nDataIndex < nDataCount; ++nDataIndex) {
            const RichTextLineInfo& infoOld = *m_lineTextInfo[nDataIndex];
            const RichTextLineInfo& infoNew = *lineTextInfoList[nDataIndex];
            ASSERT(infoOld.GetLineTextView() == infoNew.GetLineTextView());
            ASSERT(infoOld.m_nLineTextLen == infoNew.m_nLineTextLen);
            ASSERT(infoOld.m_rowInfo.size() == infoNew.m_rowInfo.size());

            const size_t nRowCount = infoOld.m_rowInfo.size();
            for (size_t nRow = 0; nRow < nRowCount; ++nRow) {
                const RichTextRowInfo& rowOld = infoOld.m_rowInfo[nRow];
                const RichTextRowInfo& rowNew = infoNew.m_rowInfo[nRow];
                ASSERT(rowOld.m_rowRect == rowNew.m_rowRect);
                ASSERT(rowOld.m_charInfo.CharCount() == rowNew.m_charInfo.CharCount());
                ASSERT(rowOld.m_charInfo == rowNew.m_charInfo);
            }
        }

        //Compare draw cache data
        if ((m_spDrawRichTextCache != nullptr) && (spDrawRichTextCacheNew != nullptr)) {
            bool bRet = m_pRender->IsDrawRichTextCacheEqual(*m_spDrawRichTextCache, *spDrawRichTextCacheNew);
            ASSERT(bRet);
        }
    }
    #endif
#endif
}

bool RichEditData::SetText(const std::wstring& text)
{
    PerformanceUtil statPerformance("RichEditData::SetText");
    if (text.empty()) {
        Clear();
        return true;
    }

    //Clear appended empty lines
    RemoveEmptyLine(m_lineTextInfo);

    //Source of the entire text (uses a temporary string when truncation is needed or when it contains L'\0')
    const std::wstring* pSourceText = &text;
    std::wstring textLimit;
    std::wstring validText;
    int32_t nLimitLength = m_pRichText->GetTextLimitLength();
    if ((nLimitLength > 0) && ((int32_t)text.size() > nLimitLength)){
        //Truncate the string
        textLimit = text;
        if (text.find(L'\0') != std::wstring::npos) {
            //If it contains L'\0' characters, truncation handling is required
            textLimit = text.c_str();
        }
        TruncateLimitText(textLimit, nLimitLength);
        pSourceText = &textLimit;
    }
    else if (text.find(L'\0') != std::wstring::npos) {
        //If it contains L'\0' characters, truncation handling is required
        validText = text.c_str();
        pSourceText = &validText;
    }

    std::vector<std::wstring_view> lineTextViewList;
    {
        std::wstring_view textView = *pSourceText;
        SplitLines(textView, lineTextViewList);
    }
    
    const size_t nLineCount = lineTextViewList.size();
    bool bTextChanged = false;
    if (m_lineTextInfo.size() == lineTextViewList.size()) { //Compare whether the text content has changed
        //First compare string lengths
        for (size_t nIndex = 0; nIndex < nLineCount; ++nIndex) {
            if (m_lineTextInfo[nIndex]->m_nLineTextLen != lineTextViewList[nIndex].size()) {
                bTextChanged = true;
                break;
            }
        }
        if (!bTextChanged) {
            //If the lengths are all equal, compare the string contents
            for (size_t nIndex = 0; nIndex < nLineCount; ++nIndex) {
                if (m_lineTextInfo[nIndex]->GetLineTextView() != lineTextViewList[nIndex]) {
                    bTextChanged = true;
                    break;
                }
            }
        }
    }
    else {
        bTextChanged = true;
    }
    if (bTextChanged) {
        RichTextLineInfoList lineTextInfo;
        if (nLineCount > 0) {
            //Save only one copy of the entire text; each line shares this storage via offsets to avoid copying line by line
            //(Offsets are calculated relative to the start of the entire text; the copy here is identical to the source text)
            std::shared_ptr<UiStringW> spText = std::make_shared<UiStringW>(*pSourceText);
            const std::wstring::value_type* pSourceData = pSourceText->c_str();
            const size_t nTextSize = pSourceText->size();
            lineTextInfo.resize(nLineCount);
            for (size_t nIndex = 0; nIndex < nLineCount; ++nIndex) {
                const std::wstring_view& lineTextView = lineTextViewList[nIndex];
                ASSERT_UNUSED_VARIABLE((lineTextView.data() >= pSourceData) && ((lineTextView.data() + lineTextView.size()) <= (pSourceData + nTextSize)));
                RichTextLineInfoPtr& lineText = lineTextInfo[nIndex];
                lineText = make_share_ptr<RichTextLineInfo>();
                lineText->m_lineText.SetShareText(spText, (uint32_t)(lineTextView.data() - pSourceData));
                lineText->m_nLineTextLen = (uint32_t)lineTextView.size();
                CheckLineTextData(lineTextInfo, nIndex);
            }
        }
        m_lineTextInfo.swap(lineTextInfo);
        SetCacheDirty(true);
        ClearUndoList();
    }
    else if (!m_bCacheDirty){
        //Check and append empty lines
        AppendEmptyLine(m_lineTextInfo);
    }
    return bTextChanged;
}

void RichEditData::SplitLines(const std::wstring_view& textView, std::vector<std::wstring_view>& lineTextViewList) const
{
    if (textView.empty()) {
        return;
    }
    if (m_bSingleLineMode || m_pRichText->IsTextPasswordMode()) {
        //In single-line text mode and password mode, do not split into lines
        lineTextViewList.push_back(textView);
        return;
    }
    //Multi-line text mode
    std::vector<size_t> lineSeprators;
    const size_t nTextLen = textView.size();
    for (size_t nTextIndex = 0; nTextIndex < nTextLen; ++nTextIndex) {
        if (textView[nTextIndex] == L'\n') {
            lineSeprators.push_back(nTextIndex);
        }
    }
    if (lineSeprators.empty()) {
        //No newline separator: single line
        lineTextViewList.push_back(std::wstring_view(textView.data(), textView.size()));
    }
    else {
        //With newline separators, split into multiple lines and keep the newline characters
        size_t nLastIndex = 0;
        size_t nCurrentIndex = 0;
        size_t nCharCount = 0;
        const size_t nLineSepCount = lineSeprators.size();
        for (size_t nLine = 0; nLine < nLineSepCount; ++nLine) {
            if (nLine == 0) {
                //First line
                nLastIndex = 0;
                nCurrentIndex = lineSeprators[nLine];
                ASSERT(nCurrentIndex < textView.size());
                nCharCount = nCurrentIndex - nLastIndex + 1;
                if (nCharCount > 0) {
                    lineTextViewList.push_back(std::wstring_view(textView.data(), nCharCount));
                }
            }
            else {
                //Middle line
                nLastIndex = lineSeprators[nLine - 1];
                nCurrentIndex = lineSeprators[nLine];
                ASSERT(nCurrentIndex > nLastIndex);
                ASSERT(nCurrentIndex < textView.size());
                nCharCount = nCurrentIndex - nLastIndex;
                if (nCharCount > 0) {
                    lineTextViewList.push_back(std::wstring_view(textView.data() + nLastIndex + 1, nCharCount));
                }
            }

            if (nLine == (nLineSepCount - 1)) {
                //Last line: add the final line data
                nLastIndex = lineSeprators[nLine];
                nCurrentIndex = textView.size() - 1;
                ASSERT(nCurrentIndex >= nLastIndex);
                nCharCount = nCurrentIndex - nLastIndex;
                if (nCharCount > 0) {
                    lineTextViewList.push_back(std::wstring_view(textView.data() + nLastIndex + 1, nCharCount));
                }
            }
        }
    }
}

void RichEditData::GetTextView(std::vector<std::wstring_view>& textView) const
{
    const size_t nLineCount = m_lineTextInfo.size();
    for (size_t nIndex = 0; nIndex < nLineCount; ++nIndex) {
        const RichTextLineInfo& lineText = *m_lineTextInfo[nIndex];
        CheckLineTextData(m_lineTextInfo, nIndex);
        if (lineText.m_nLineTextLen > 0) {
            textView.push_back(std::wstring_view(lineText.m_lineText.data(), lineText.m_nLineTextLen));
        }
    }
}

void RichEditData::GetTextView(std::vector<std::wstring_view>& textView, size_t nFirstLine, size_t nLineCount) const
{
    textView.clear();
    const size_t nTotalLineCount = m_lineTextInfo.size();
    if ((nFirstLine >= nTotalLineCount) || (nLineCount == 0)) {
        return;
    }
    size_t nEndLine = nFirstLine + nLineCount;
    if (nEndLine > nTotalLineCount) {
        nEndLine = nTotalLineCount;
    }
    textView.reserve(nEndLine - nFirstLine);
    for (size_t nIndex = nFirstLine; nIndex < nEndLine; ++nIndex) {
        const RichTextLineInfo& lineText = *m_lineTextInfo[nIndex];
        CheckLineTextData(m_lineTextInfo, nIndex);
        if (lineText.m_nLineTextLen > 0) {
            textView.push_back(std::wstring_view(lineText.m_lineText.data(), lineText.m_nLineTextLen));
        }
    }
}

size_t RichEditData::GetTextLength() const
{
    size_t nTextLen = 0;
    const size_t nLineCount = m_lineTextInfo.size();
    for (size_t nIndex = 0; nIndex < nLineCount; ++nIndex) {
        const RichTextLineInfo& lineText = *m_lineTextInfo[nIndex];
        CheckLineTextData(m_lineTextInfo, nIndex);
        nTextLen += lineText.m_nLineTextLen;
    }
    return nTextLen;
}

bool RichEditData::IsEmpty() const
{
    bool bEmpty = true;
    const size_t nLineCount = m_lineTextInfo.size();
    for (size_t nIndex = 0; nIndex < nLineCount; ++nIndex) {
        const RichTextLineInfo& lineText = *m_lineTextInfo[nIndex];
        if (lineText.m_nLineTextLen > 0) {
            bEmpty = false;
            break;
        }
    }
    return bEmpty;
}

std::wstring RichEditData::GetText() const
{
    std::wstring text;
    text.reserve(GetTextLength() + 2);
    std::vector<std::wstring_view> textViewList;
    GetTextView(textViewList);
    for (const std::wstring_view& textView : textViewList) {
        text += textView;
    }
    return text;
}

bool RichEditData::FindLineTextPos(int32_t nStartChar, int32_t nEndChar,
                                   size_t& nStartLine, size_t& nEndLine,
                                   size_t& nStartCharLineOffset, size_t& nEndCharLineOffset) const
{
    //This function does not need to calculate character rectangles
    ASSERT((nStartChar >= 0) && (nEndChar >= 0) && (nEndChar >= nStartChar));
    if ((nStartChar < 0) || (nEndChar < 0) || (nStartChar > nEndChar)) {
        return false;
    }
    if (m_lineTextInfo.empty()) {
        //Currently empty
        nStartLine = 0;
        nEndLine = 0;
        nStartCharLineOffset = 0;
        nEndCharLineOffset = 0;
        if ((nStartChar == 0) && (nEndChar == 0)) {
            return true;
        }
        return false;
    }

    constexpr const size_t nNotFound = (size_t)-1;
    nStartLine = nNotFound;                 //Start line
    nEndLine = nNotFound;                   //End line
    size_t nStartCharBaseLen = nNotFound;   //Total length before the start line
    size_t nEndCharBaseLen = nNotFound;     //Total length before the end line
    nStartCharLineOffset = nNotFound;       //Offset of the start character within the start line
    nEndCharLineOffset = nNotFound;         //Offset of the end character within the end line
    size_t nTextLen = 0;                    //Total text length
    const size_t nLineCount = m_lineTextInfo.size();
    for (size_t nIndex = 0; nIndex < nLineCount; ++nIndex) {
        const RichTextLineInfo& lineText = *m_lineTextInfo[nIndex];
        CheckLineTextData(m_lineTextInfo, nIndex);
        nTextLen += lineText.m_nLineTextLen;
        if ((nStartChar < (int32_t)nTextLen) && (nStartLine == nNotFound)) {
            nStartLine = nIndex;
            nStartCharBaseLen = nTextLen - lineText.m_nLineTextLen;
            nStartCharLineOffset = (size_t)nStartChar - nStartCharBaseLen;
            ASSERT(nStartCharLineOffset < lineText.m_nLineTextLen);
        }
        if ((nEndChar < (int32_t)nTextLen) && (nEndLine == nNotFound)) {
            nEndLine = nIndex;
            nEndCharBaseLen = nTextLen - lineText.m_nLineTextLen;
            nEndCharLineOffset = (size_t)nEndChar - nEndCharBaseLen;
            ASSERT(nEndCharLineOffset < lineText.m_nLineTextLen);
        }
        if ((nStartLine != nNotFound) && (nEndLine != nNotFound)) {
            break;
        }
        if (nIndex == (nLineCount - 1)) {
            //Last line
            if ((nStartChar == (int32_t)nTextLen) && (nStartLine == nNotFound)) {
                nStartLine = nIndex;
                nStartCharBaseLen = nTextLen - lineText.m_nLineTextLen;
                nStartCharLineOffset = (size_t)nStartChar - nStartCharBaseLen;
                ASSERT(nStartCharLineOffset == lineText.m_nLineTextLen);
            }
            if ((nEndChar == (int32_t)nTextLen) && (nEndLine == nNotFound)) {
                nEndLine = nIndex;
                nEndCharBaseLen = nTextLen - lineText.m_nLineTextLen;
                nEndCharLineOffset = (size_t)nEndChar - nEndCharBaseLen;
                ASSERT(nEndCharLineOffset == lineText.m_nLineTextLen);
            }
        }
    }
    if ((nStartLine != nNotFound) && (nEndLine != nNotFound) &&
        (nStartCharLineOffset != nNotFound) && (nEndCharLineOffset != nNotFound)) {
        ASSERT(nEndLine >= nStartLine);
        return true;
    }
    return false;
}

bool RichEditData::ReplaceText(int32_t nStartChar, int32_t nEndChar, const std::wstring& text, bool bCanUndo, bool bClearRedo, bool bMergeUndo)
{
    PerformanceUtil statPerformance("RichEditData::ReplaceText");
    ASSERT((nStartChar >= 0) && (nEndChar >= 0) && (nEndChar >= nStartChar));
    if ((nStartChar < 0) || (nEndChar < 0) || (nStartChar > nEndChar)) {
        return false;
    }

    int32_t nLimitLength = m_pRichText->GetTextLimitLength();
    int32_t nTextLenDiff = (int32_t)text.size() - (nEndChar - nStartChar);
    if ((nTextLenDiff > 0) && (nLimitLength > 0)) {
        //The string will grow; check whether the string length exceeds the limit
        int32_t nDestTextLen = (int32_t)GetTextLength() + nTextLenDiff;
        if (nDestTextLen > nLimitLength) {
            //Exceeds length limit: notify the caller (used to trigger the text-overflow event) and return an error
            m_pRichText->OnTextLimitExceeded();
            return false;
        }
    }

    //Check and calculate character positions
    CheckCalcTextRects();

    //Clear appended empty lines
    RemoveEmptyLine(m_lineTextInfo);

    constexpr const size_t nNotFound = (size_t)-1;
    size_t nStartLine = nNotFound;              //Start line
    size_t nEndLine = nNotFound;                //End line
    size_t nStartCharLineOffset = nNotFound;    //Offset of the start character within the start line
    size_t nEndCharLineOffset = nNotFound;      //Offset of the end character within the end line
    if (!FindLineTextPos(nStartChar, nEndChar, nStartLine, nEndLine, nStartCharLineOffset, nEndCharLineOffset)) {
        return false;
    }

    std::wstring oldText; //Old text content

    //Whether an undo operation needs to be recorded
    if (m_nUndoLimit == 0) {
        bCanUndo = false;
    }
    if (bCanUndo && (nEndChar > nStartChar)) {
        oldText = GetTextRange(nStartChar, nEndChar);
    }
    //Operation result
    std::wstring_view startLineTextView; //Remaining text of the start line
    std::wstring_view endLineTextView;   //Remaining text of the end line
    if (nStartLine == nEndLine) {
        //On the same line
        if (nStartLine < m_lineTextInfo.size()) {
            const RichTextLineInfo& lineText = *m_lineTextInfo[nStartLine];
            std::wstring_view textView = lineText.GetLineTextView();
            startLineTextView = textView.substr(0, nStartCharLineOffset); //Text kept to the start of the line
            if (nEndCharLineOffset < textView.size()) {
                endLineTextView = textView.substr(nEndCharLineOffset);        //Text kept to the end of the line
            }
        }
    }
    else if (nEndLine > nStartLine) {
        //On different lines
        ASSERT(nEndLine < m_lineTextInfo.size());
        if (nEndLine >= m_lineTextInfo.size()) {
            //Error
            return false;
        }
        for (size_t nIndex = nStartLine; nIndex <= nEndLine; ++nIndex) {
            const RichTextLineInfo& lineText = *m_lineTextInfo[nIndex];
            std::wstring_view textView = lineText.GetLineTextView();
            if (nIndex == nStartLine) {
                //First line: text kept to the start of the line
                startLineTextView = textView.substr(0, nStartCharLineOffset);
            }
            else if (nIndex == nEndLine) {
                //Last line: text kept to the end of the line
                if (nEndCharLineOffset < textView.size()) {
                    endLineTextView = textView.substr(nEndCharLineOffset);
                }
            }
        }
    }

    //Assemble the changed new text and split lines again
    std::wstring newText;
    newText.reserve(startLineTextView.size() + text.size() + endLineTextView.size() + 1);
    newText = startLineTextView;
    newText += text;
    newText += endLineTextView;

    //Lines to delete
    std::vector<size_t> deletedLines;
    for (size_t nIndex = nStartLine; nIndex <= nEndLine; ++nIndex) {
        deletedLines.push_back(nIndex);
    }
    //Delete in reverse order
    if (!deletedLines.empty()) {
        int32_t nDelIndex = (int32_t)deletedLines.size() - 1;
        for (; nDelIndex >= 0; --nDelIndex) {
            if (deletedLines[nDelIndex] < m_lineTextInfo.size()) {
                m_lineTextInfo.erase(m_lineTextInfo.begin() + deletedLines[nDelIndex]);
            }
        }
    }

    std::wstring_view newTextView = newText;
    std::vector<std::wstring_view> lineTextViewList;
    SplitLines(newTextView, lineTextViewList);

    size_t nNewLineCount = 0;
    for (const std::wstring_view& textView : lineTextViewList) {
        if (!textView.empty()) {
            //Insert new lines
            RichTextLineInfoPtr lineTextInfo = make_share_ptr<RichTextLineInfo>();
            lineTextInfo->m_lineText = textView;
            lineTextInfo->m_nLineTextLen = (uint32_t)textView.size();
            m_lineTextInfo.insert(m_lineTextInfo.begin() + nStartLine + nNewLineCount, lineTextInfo);
            ++nNewLineCount;
        }
    }

    //Lines with changed text
    std::vector<size_t> modifiedLines;
    for (size_t nIndex = 0; nIndex < nNewLineCount; ++nIndex) {
        modifiedLines.push_back(nStartLine + nIndex);
    }

    if (!m_bCacheDirty && (!modifiedLines.empty() || !deletedLines.empty())) {
        //Modified lines need recalculation (incremental calculation)
        if ((m_lineTextInfo.size() <= 1) || m_pRichText->IsTextPasswordMode()) {
            //In single-line mode, password mode, or when the text is empty, do a full draw
            CalcTextRectsFull();
        }
        else {
            //In multi-line mode, use incremental drawing
            RemoveEmptyLine(m_lineTextInfo);
            CalcTextRectsPart(nStartLine, modifiedLines, deletedLines);
            AppendEmptyLine(m_lineTextInfo);
        }
    }
    if (bCanUndo) {
        //Generate the undo list
        AddToUndoList(nStartChar, text, oldText, bMergeUndo);
    }
    else if (bClearRedo){
        ClearUndoList();
    }
    return true;
}

std::wstring RichEditData::GetTextRange(int32_t nStartChar, int32_t nEndChar) const
{
    if ((nStartChar < 0) || (nEndChar < 0) || (nStartChar >= nEndChar)) {
        return std::wstring();
    }

    constexpr const size_t nNotFound = (size_t)-1;
    size_t nStartLine = nNotFound;              //Start line
    size_t nEndLine = nNotFound;                //End line
    size_t nStartCharLineOffset = nNotFound;    //Offset of the start character within the start line
    size_t nEndCharLineOffset = nNotFound;      //Offset of the end character within the end line
    if (!FindLineTextPos(nStartChar, nEndChar, nStartLine, nEndLine, nStartCharLineOffset, nEndCharLineOffset)) {
        return std::wstring();
    }

    std::wstring selText; //Text content
    if (nStartLine == nEndLine) {
        //On the same line
        const RichTextLineInfo& lineText = *m_lineTextInfo[nStartLine];
        std::wstring newText(lineText.GetLineTextView());
        if (nEndCharLineOffset > nStartCharLineOffset) {
            //Has selected text
            size_t nCharCount = nEndCharLineOffset - nStartCharLineOffset;
            selText = newText.substr(nStartCharLineOffset, nCharCount);
        }
    }
    else if (nEndLine > nStartLine) {
        //On different lines
        std::wstring newText;
        for (size_t nIndex = nStartLine; nIndex <= nEndLine; ++nIndex) {
            const RichTextLineInfo& lineText = *m_lineTextInfo[nIndex];
            newText = lineText.GetLineTextView();
            if (nIndex == nStartLine) {
                //First line: select to the end of the line
                selText = newText.substr(nStartCharLineOffset);
            }
            else if (nIndex == nEndLine) {
                //Last line: select to the start of the line
                newText = lineText.GetLineTextView();
                if (nEndCharLineOffset > 0) {
                    selText += newText.substr(0, nEndCharLineOffset);
                }                    
            }
            else {
                //Middle line
                selText += lineText.GetLineTextView();
            }
        }
    }
    return selText;
}

bool RichEditData::HasTextRange(int32_t nStartChar, int32_t nEndChar) const
{
    if ((nStartChar < 0) || (nEndChar < 0) || (nStartChar >= nEndChar)) {
        return false;
    }
    constexpr const size_t nNotFound = (size_t)-1;
    size_t nStartLine = nNotFound;              //Start line
    size_t nEndLine = nNotFound;                //End line
    size_t nStartCharLineOffset = nNotFound;    //Offset of the start character within the start line
    size_t nEndCharLineOffset = nNotFound;      //Offset of the end character within the end line
    if (!FindLineTextPos(nStartChar, nEndChar, nStartLine, nEndLine, nStartCharLineOffset, nEndCharLineOffset)) {
        return false;
    }

    bool bHasText = false;
    if (nStartLine == nEndLine) {
        //On the same line
        bHasText = (nEndCharLineOffset > nStartCharLineOffset) ? true : false;
    }
    else if (nEndLine > nStartLine) {
        //On different lines
        bHasText = true;
    }
    return bHasText;
}

void RichEditData::SetSingleLineMode(bool bSingleLineMode)
{
    if (m_bSingleLineMode != bSingleLineMode) {
        m_bSingleLineMode = bSingleLineMode;
        SetCacheDirty(true);

        //Switch between single-line mode and multi-line mode
        std::wstring text = GetText();
        SetText(text);
    }
}

bool RichEditData::IsSingleLineMode() const
{
    return m_bSingleLineMode;
}

bool RichEditData::GetCharLineRowIndex(int32_t nCharIndex, size_t& nLineNumber, size_t& nLineRowIndex, size_t& nStartCharRowOffset) const
{
    ASSERT(!m_bCacheDirty);
    ASSERT(nCharIndex >= 0);
    if (nCharIndex < 0) {
        return false;
    }
    bool bFound = false;
    size_t nTextLen = 0; //Total text length
    const RichTextLineInfoList& lineTextInfoList = m_lineTextInfo;
    const size_t nLineCount = lineTextInfoList.size();
    for (size_t nLineIndex = 0; nLineIndex < nLineCount; ++nLineIndex) {
        ASSERT(lineTextInfoList[nLineIndex] != nullptr);
        const RichTextLineInfo& lineTextInfo = *lineTextInfoList[nLineIndex];
        CheckLineTextData(lineTextInfoList, nLineIndex);
        nTextLen += lineTextInfo.m_nLineTextLen;
        if ((size_t)nCharIndex < nTextLen) {
            const size_t nStartBaseLen = nTextLen - lineTextInfo.m_nLineTextLen;
            const size_t nStartLineOffset = (size_t)nCharIndex - nStartBaseLen;
            ASSERT(nStartLineOffset < lineTextInfo.m_nLineTextLen);
            //Locate within this physical line, then determine which logical line
            size_t nRowTextLen = 0;
            const size_t nRowCount = lineTextInfo.m_rowInfo.size();
            for (size_t nRow = 0; nRow < nRowCount; ++nRow) {
                const RichTextRowInfo& rowInfo = lineTextInfo.m_rowInfo[nRow];
                nRowTextLen += rowInfo.m_charInfo.CharCount();
                if (nStartLineOffset < nRowTextLen) {
                    //Locate within this logical line
                    const size_t nStartCharBaseLen = nRowTextLen - rowInfo.m_charInfo.CharCount();
                    bFound = true;
                    nStartCharRowOffset = (size_t)nStartLineOffset - nStartCharBaseLen;
                    nLineNumber = nLineIndex;
                    nLineRowIndex = nRow;
                    break;
                }
            }
            break;
        }
        else if (((size_t)nCharIndex == nTextLen) && (nLineIndex == (nLineCount - 1))) {
            //Position after the last character of the last line
            const size_t nRowCount = lineTextInfo.m_rowInfo.size();
            if (nRowCount > 0) {
                const RichTextRowInfo& rowInfo = lineTextInfo.m_rowInfo[nRowCount - 1];                
                nStartCharRowOffset = rowInfo.m_charInfo.CharCount();
                nLineNumber = nLineIndex;
                nLineRowIndex = nRowCount - 1;
                bFound = true;
                break;
            }
            else {
                //Case of an empty line
                nStartCharRowOffset = 0;
                nLineNumber = nLineIndex;
                nLineRowIndex = 0;
                bFound = true;
                break;
            }
        }
    }
    return bFound;
}

const RichTextRowInfo* RichEditData::GetRowInfoFromPoint(const UiPoint& pt) const
{
    ASSERT(!m_bCacheDirty);
    const RichTextRowInfo* pRowInfo = nullptr;
    const RichTextLineInfoList& lineTextInfoList = m_lineTextInfo;
    const size_t nLineCount = lineTextInfoList.size();
    for (size_t nLineIndex = 0; nLineIndex < nLineCount; ++nLineIndex) {
        ASSERT(lineTextInfoList[nLineIndex] != nullptr);
        const RichTextLineInfo& lineTextInfo = *lineTextInfoList[nLineIndex];
        const size_t nRowCount = lineTextInfo.m_rowInfo.size();
        for (size_t nRow = 0; nRow < nRowCount; ++nRow) {
            const RichTextRowInfo& rowInfo = lineTextInfo.m_rowInfo[nRow];
            const UiRectF& rowRect = rowInfo.m_rowRect;
            if ((pt.y >= rowRect.top) && (pt.y < rowRect.bottom)) {
                pRowInfo = &lineTextInfo.m_rowInfo[nRow];
                break;
            }
        }
        if (pRowInfo != nullptr) {
            break;
        }
    }
    return pRowInfo;
}

const RichTextRowInfo* RichEditData::GetCharRowInfo(int32_t nCharIndex, size_t& nStartCharRowOffset) const
{
    ASSERT(!m_bCacheDirty);
    size_t nLineNumber = 0;
    size_t nLineRowIndex = 0;
    const RichTextRowInfo* pRowInfo = nullptr;
    if (GetCharLineRowIndex(nCharIndex, nLineNumber, nLineRowIndex, nStartCharRowOffset)) {
        if (nLineNumber < m_lineTextInfo.size()) {
            const RichTextLineInfo& lineTextInfo = *m_lineTextInfo[nLineNumber];
            if (nLineRowIndex < lineTextInfo.m_rowInfo.size()) {
                pRowInfo = &lineTextInfo.m_rowInfo[nLineRowIndex];
            }
        }
    }
    return pRowInfo;
}

const RichTextRowInfo* RichEditData::GetFirstRowInfo() const
{
    ASSERT(!m_bCacheDirty);
    const RichTextRowInfo* pRowInfo = nullptr;
    const RichTextLineInfoList& lineTextInfoList = m_lineTextInfo;
    if (!lineTextInfoList.empty()) {
        const RichTextLineInfo& lineTextInfo = *lineTextInfoList[0];
        ASSERT(!lineTextInfo.m_rowInfo.empty());
        if (!lineTextInfo.m_rowInfo.empty()) {
            pRowInfo = &lineTextInfo.m_rowInfo[0];
        }
    }
    return pRowInfo;
}

const RichTextRowInfo* RichEditData::GetLastRowInfo() const
{
    ASSERT(!m_bCacheDirty);
    const RichTextRowInfo* pRowInfo = nullptr;
    const RichTextLineInfoList& lineTextInfoList = m_lineTextInfo;
    const size_t nLineCount = lineTextInfoList.size();
    if (nLineCount != 0) {
        const RichTextLineInfo& lineTextInfo = *lineTextInfoList[nLineCount - 1];
        //ASSERT(!lineTextInfo.m_rowInfo.empty());
        const size_t nRowCount = lineTextInfo.m_rowInfo.size();
        if (nRowCount != 0) {
            pRowInfo = &lineTextInfo.m_rowInfo[nRowCount - 1];
        }
    }
    return pRowInfo;
}

size_t RichEditData::GetRowInfoStartIndex(const RichTextRowInfo* pRowInfo) const
{
    ASSERT(!m_bCacheDirty);
    size_t nStartIndex = (size_t)-1;
    size_t nTextLen = 0; //Total text length
    const RichTextLineInfoList& lineTextInfoList = m_lineTextInfo;
    const size_t nLineCount = lineTextInfoList.size();
    for (size_t nLineIndex = 0; nLineIndex < nLineCount; ++nLineIndex) {
        ASSERT(lineTextInfoList[nLineIndex] != nullptr);
        const RichTextLineInfo& lineTextInfo = *lineTextInfoList[nLineIndex];
        CheckLineTextData(lineTextInfoList, nLineIndex);

        size_t nRowTextLen = 0;
        const size_t nRowCount = lineTextInfo.m_rowInfo.size();
        for (size_t nRow = 0; nRow < nRowCount; ++nRow) {
            const RichTextRowInfo& rowInfo = lineTextInfo.m_rowInfo[nRow];
            if (&lineTextInfo.m_rowInfo[nRow] == pRowInfo) {
                //Found this line
                nStartIndex = nTextLen + nRowTextLen;
                break;
            }
            nRowTextLen += rowInfo.m_charInfo.CharCount();
        }

        nTextLen += lineTextInfo.m_nLineTextLen;
        if (nStartIndex != (size_t)-1) {
            break;
        }
    }
    return nStartIndex;
}

void RichEditData::UpdateRowInfo(size_t nDrawStartLineIndex)
{
    RichTextLineInfoList& lineTextInfoList = m_lineTextInfo;
    const size_t nLineCount = lineTextInfoList.size();
    ASSERT(nDrawStartLineIndex < nLineCount);
    if (nDrawStartLineIndex >= nLineCount) {
        return;
    }
    size_t nLineIndex = nDrawStartLineIndex;
    if (nDrawStartLineIndex > 0) {
        nLineIndex -= 1;//Start from the previous line to get its bottom coordinate
    }
    float fLastRowHeight = 0.0f;   //Line height of this line
    float fLastBottomValue = 0.0f; //Bottom value of the previous line
    for (; nLineIndex < nLineCount; ++nLineIndex) {
        ASSERT(lineTextInfoList[nLineIndex] != nullptr);
        if (lineTextInfoList[nLineIndex] == nullptr) {
            continue;
        }
        const size_t nLineRowCount = lineTextInfoList[nLineIndex]->m_rowInfo.size();
        ASSERT((nLineRowCount > 0) || (nLineIndex == (nLineCount - 1)));
        for (size_t nLineRowIndex = 0; nLineRowIndex < nLineRowCount; ++nLineRowIndex) {
            UiRectF& rowRect = lineTextInfoList[nLineIndex]->m_rowInfo[nLineRowIndex].m_rowRect;
            if (nLineIndex >= nDrawStartLineIndex) {
                //Update the vertical coordinate of this line
                fLastRowHeight = rowRect.bottom - rowRect.top;
                rowRect.top = fLastBottomValue;
                rowRect.bottom = rowRect.top + fLastRowHeight;
            }
            fLastBottomValue = rowRect.bottom;
        }        
    }
}

UiPoint RichEditData::PosForEmptyText() const
{
    UiRect rcDrawRect = m_pRichText->GetRichTextDrawRect();
    HorAlignType hAlignType = GetHAlignType();
    VerAlignType vAlignType = GetVAlignType();
    UiPoint pt;
    if (hAlignType == HorAlignType::kAlignCenter) {
        pt.x = rcDrawRect.Width() / 2;
    }
    else if (hAlignType == HorAlignType::kAlignRight) {
        pt.x = rcDrawRect.Width();
    }
    else {
        pt.x = 0;
    }

    if (vAlignType == VerAlignType::kAlignCenter) {
        const int32_t nRowHeight = m_pRichText->GetTextRowHeight();
        if (rcDrawRect.Height() <= nRowHeight) {
            pt.y = 0;
        }
        else {
            pt.y = rcDrawRect.Height() / 2;
            if (nRowHeight > 0) {
                pt.y -= nRowHeight / 2;
                if (pt.y < 0) {
                    pt.y = 0;
                }
            }
        }
    }
    else if (vAlignType == VerAlignType::kAlignBottom) {
        const int32_t nRowHeight = m_pRichText->GetTextRowHeight();
        if (rcDrawRect.Height() <= nRowHeight) {
            pt.y = 0;
        }
        else {
            pt.y = rcDrawRect.Height();
            if (nRowHeight > 0) {
                pt.y -= nRowHeight;
                if (pt.y < 0) {
                    pt.y = 0;
                }
            }
        }
    }
    else {
        pt.y = 0;
    }
    return pt;
}

UiPoint RichEditData::CaretPosFromChar(int32_t nCharIndex)
{
    //Check and calculate character positions
    CheckCalcTextRects();

    if (m_rcTextDrawRect.IsEmpty()) {
        //The drawing area is empty
        return UiPoint(m_rcTextDrawRect.left, m_rcTextDrawRect.top);
    }

    UiPoint cursorPos;
    if (m_lineTextInfo.empty()) {
        //Empty text
        cursorPos = PosForEmptyText();
        if (GetHAlignType() == HorAlignType::kAlignRight) {
            cursorPos.x -= m_pRichText->GetTextCaretWidth();
        }
    }
    else if (nCharIndex < 0) {
        //Invalid parameter
        cursorPos.x = 0;
        cursorPos.y = 0;
    }
    else {
        size_t nStartCharRowOffset = 0;
        const RichTextRowInfo* spRowInfo = GetCharRowInfo(nCharIndex, nStartCharRowOffset);
        if (spRowInfo != nullptr) {
            const RichTextRowInfo& rowInfo = *spRowInfo;
            const size_t nIndexOffset = nStartCharRowOffset;
            cursorPos.y = (int32_t)rowInfo.m_rowRect.top;
            cursorPos.x = (int32_t)(rowInfo.m_rowRect.left + rowInfo.m_charInfo.CharX(nIndexOffset));
        }        
        else {
            //Get the top-right coordinate of the last character
            spRowInfo = GetLastRowInfo();
            if (spRowInfo != nullptr) {
                const RichTextRowInfo& rowInfo = *spRowInfo;
                cursorPos.y = (int32_t)rowInfo.m_rowRect.top;
                const size_t nCharCount = rowInfo.m_charInfo.CharCount();
                cursorPos.x = (int32_t)ui::CEILF(rowInfo.m_rowRect.left + rowInfo.m_charInfo.CharX(nCharCount));
            }
        }
    }

    //Convert to external coordinates
    ConvertToExternal(cursorPos);
    return cursorPos;
}

UiRect RichEditData::GetCharRowRect(int32_t nCharIndex)
{
    //Check and calculate character positions
    CheckCalcTextRects();

    UiRect rowRect;
    if (m_lineTextInfo.empty()) {
        //Empty text
        if (nCharIndex == 0) {
            const int32_t nRowHeight = m_pRichText->GetTextRowHeight();
            const UiRect rc = m_pRichText->GetRichTextDrawRect();
            UiPoint pt = PosForEmptyText();
            rowRect.left = 0;
            rowRect.right = rc.Width();
            rowRect.top = pt.y;
            rowRect.bottom = rowRect.top + nRowHeight;
        }
    }
    else {
        size_t nStartCharRowOffset = 0;
        const RichTextRowInfo* spRowInfo = GetCharRowInfo(nCharIndex, nStartCharRowOffset);
        if (spRowInfo != nullptr) {
            const RichTextRowInfo& rowInfo = *spRowInfo;
            const UiRectF& rowRectF = rowInfo.m_rowRect;
            UiRect rc = m_pRichText->GetRichTextDrawRect();
            rowRect.left = 0;
            rowRect.right = std::max(rc.Width(), (int32_t)rowRectF.Width());
            rowRect.top = (int32_t)rowRectF.top;
            rowRect.bottom = (int32_t)ui::CEILF(rowRectF.bottom);
        }
    }

    //Convert to external coordinates
    ConvertToExternal(rowRect);
    return rowRect;
}

UiPoint RichEditData::PosFromChar(int32_t nCharIndex)
{
    //Check and calculate character positions
    CheckCalcTextRects();

    UiPoint pt;
    if (m_lineTextInfo.empty()) {
        //Empty text
        pt = PosForEmptyText();
    }
    else if (nCharIndex < 0) {
        //Invalid parameter
        pt.x = 0;
        pt.y = 0;
    }
    else {     
        size_t nStartCharRowOffset = 0;
        const RichTextRowInfo* spRowInfo = GetCharRowInfo(nCharIndex, nStartCharRowOffset);
        if (spRowInfo != nullptr) {
            const RichTextRowInfo& rowInfo = *spRowInfo;
            const size_t nIndexOffset = nStartCharRowOffset;
            pt.y = (int32_t)rowInfo.m_rowRect.top;
            pt.x = (int32_t)(rowInfo.m_rowRect.left + rowInfo.m_charInfo.CharX(nIndexOffset));
        }
        else {
            //Get the top-left coordinate of the last character
            spRowInfo = GetLastRowInfo();
            if (spRowInfo != nullptr) {
                const RichTextRowInfo& rowInfo = *spRowInfo;
                pt.y = (int32_t)rowInfo.m_rowRect.top;
                if (!rowInfo.m_charInfo.Empty()) {
                    const size_t nIndexOffset = rowInfo.m_charInfo.CharCount() - 1;
                    pt.x = (int32_t)(rowInfo.m_rowRect.left + rowInfo.m_charInfo.CharX(nIndexOffset));
                }
                else {
                    pt.x = (int32_t)rowInfo.m_rowRect.left;
                }
            }
        }
    }

    //Convert to external coordinates
    ConvertToExternal(pt);
    return pt;
}

int32_t RichEditData::CharFromPos(UiPoint pt)
{
    bool bAtRowEnd = false;
    return CharFromPos(pt, bAtRowEnd);
}

int32_t RichEditData::CharFromPos(UiPoint pt, bool& bAtRowEnd)
{
    bAtRowEnd = false;
    const int32_t nTextLength = (int32_t)GetTextLength();
    if (nTextLength == 0) {
        return 0;
    }

    //Check and calculate character positions
    CheckCalcTextRects();

    if (m_rcTextDrawRect.IsEmpty()) {
        //The text display area is empty
        return 0;
    }

    //Convert to internal coordinates
    ConvertToInternal(pt);

    //Align horizontally to character boundaries and vertically to line heights
    int32_t nCharPosIndex = -1;
    const RichTextRowInfo* spDestRow = nullptr;
    const RichTextRowInfo* spFirstRow = GetFirstRowInfo();
    if (spFirstRow != nullptr) {
        const UiRectF& rowRect = spFirstRow->m_rowRect;
        if (pt.y < rowRect.top) {
            //The point is above the area; locate the first line
            spDestRow = spFirstRow;
        }
    }
    if (spDestRow == nullptr) {
        const RichTextRowInfo* spLastRow = GetLastRowInfo();
        if (spLastRow != nullptr) {
            const UiRectF& rowRect = spLastRow->m_rowRect;
            if (pt.y >= rowRect.bottom) {
                //The point is below the area; locate the last line
                spDestRow = spLastRow;
            }
        }        
    }

    if (spDestRow == nullptr) {
        spDestRow = GetRowInfoFromPoint(pt);        
    }
    ASSERT(spDestRow != nullptr);
    if (spDestRow != nullptr) {
        const RichTextRowInfo& rowInfo = *spDestRow;
        const size_t nCharCount = rowInfo.m_charInfo.CharCount();
        ASSERT(!rowInfo.m_charInfo.Empty());

        if (pt.x <= rowInfo.m_rowRect.left) {
            //The point is to the left of this line; point to the line's first character
            nCharPosIndex = (int32_t)GetRowInfoStartIndex(spDestRow);
        }
        else if (pt.x >= rowInfo.m_rowRect.right) {
            //The point is to the right of this line's content; point to the line's last character
            bAtRowEnd = true;
            if ((nCharCount >= 2) && rowInfo.m_charInfo.IsNewLine(nCharCount - 1) && rowInfo.m_charInfo.IsReturn(nCharCount - 2)){
                //The line ends with CR+LF: point to the carriage return character
                nCharPosIndex = (int32_t)(GetRowInfoStartIndex(spDestRow) + rowInfo.m_charInfo.CharCount() - 2);
            }
            else if ((nCharCount >= 1) && rowInfo.m_charInfo.IsNewLine(nCharCount - 1)) {
                //The line ends with a newline: point to the newline character
                nCharPosIndex = (int32_t)(GetRowInfoStartIndex(spDestRow) + rowInfo.m_charInfo.CharCount() - 1);
            }
            else {
                //The line ends without CR or LF; point after that character
                nCharPosIndex = (int32_t)(GetRowInfoStartIndex(spDestRow) + rowInfo.m_charInfo.CharCount());
            }
        }
        else if ((nCharCount == 2) && rowInfo.m_charInfo.IsNewLine(nCharCount - 1) && rowInfo.m_charInfo.IsReturn(nCharCount - 2)) {
            //This line is empty and contains only CR+LF: point to the carriage return character
            nCharPosIndex = (int32_t)(GetRowInfoStartIndex(spDestRow) + rowInfo.m_charInfo.CharCount() - 2);
        }
        else if (nCharCount == 1) {
            //This line has only one character
            nCharPosIndex = (int32_t)GetRowInfoStartIndex(spDestRow);
        }
        else {
            const size_t nCount = rowInfo.m_charInfo.CharCount();
            for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
                if (rowInfo.m_charInfo.IsIgnoredChar(nIndex)) {
                    continue;
                }
                const float fCharX = rowInfo.m_rowRect.left + rowInfo.m_charInfo.CharX(nIndex);
                const float fCharWidth = rowInfo.m_charInfo.CharWidth(nIndex);
                if ((pt.x >= fCharX) && (pt.x < (fCharX + fCharWidth))) {
                    if (pt.x <= (fCharX + fCharWidth / 2)) {
                        //If the X coordinate is less than or equal to the center point, take the current character
                        nCharPosIndex = (int32_t)(GetRowInfoStartIndex(spDestRow) + nIndex);
                    }
                    else {
                        //If the X coordinate is greater than the center point, take the next character
                        for (size_t i = nIndex + 1; i < nCount; ++i) {
                            if (rowInfo.m_charInfo.IsLowSurrogate(i)) {
                                continue;
                            }
                            nCharPosIndex = (int32_t)(GetRowInfoStartIndex(spDestRow) + i);
                            break;
                        }
                        if (nCharPosIndex == -1) {
                            nCharPosIndex = (int32_t)(GetRowInfoStartIndex(spDestRow) + nIndex);
                        }
                    }
                    break;
                }
            }
        }
    }
    
    if (nCharPosIndex < 0) {
        nCharPosIndex = 0;
    }
    else if (nCharPosIndex > nTextLength) {
        nCharPosIndex = nTextLength;
    }
    return nCharPosIndex;
}

#if defined(WCHAR_T_IS_UTF16)
    #define SkUTF16_IsHighSurrogate(c)  (((c) & 0xFC00) == 0xD800)
    #define SkUTF16_IsLowSurrogate(c)   (((c) & 0xFC00) == 0xDC00)
#endif

int32_t RichEditData::GetNextValidCharIndex(const int32_t nCharIndex)
{
    ASSERT(nCharIndex >= 0);
    if (nCharIndex < 0) {
        return 0;
    }
    const int32_t nTextLength = (int32_t)GetTextLength();
    if (nTextLength < 1) {
        return 0;
    }
    if (nCharIndex > nTextLength) {
        return nTextLength;
    }
    //Check and calculate character positions
    CheckCalcTextRects();

    int32_t nNewCharIndex = nCharIndex;
    size_t nTextLen = 0; //Total text length
    const size_t nLineCount = m_lineTextInfo.size();
    for (size_t nIndex = 0; nIndex < nLineCount; ++nIndex) {
        const RichTextLineInfo& lineText = *m_lineTextInfo[nIndex];
        CheckLineTextData(m_lineTextInfo, nIndex);
        nTextLen += lineText.m_nLineTextLen;
        if (nCharIndex < (int32_t)nTextLen) {
            const size_t nStartCharBaseLen = nTextLen - lineText.m_nLineTextLen;
            const size_t nStartCharLineOffset = (size_t)nCharIndex - nStartCharBaseLen;
            ASSERT(nStartCharLineOffset < lineText.m_nLineTextLen);
            //Search within this line
            size_t i = nStartCharLineOffset + 1;
            while ( i < lineText.m_nLineTextLen) {
#if defined(WCHAR_T_IS_UTF16)
                const uint16_t* src = (const uint16_t*)(lineText.m_lineText.data() + i);
                if (SkUTF16_IsHighSurrogate(*src)) {
                    ASSERT(SkUTF16_IsLowSurrogate(*(src + 1)));
                    nNewCharIndex = (int32_t)(nStartCharBaseLen + i);
                    break;
                }
                else if (SkUTF16_IsLowSurrogate(*src)) {
                    i += 1;//Skip this character
                }
                else {
                    nNewCharIndex = (int32_t)(nStartCharBaseLen + i);
                    break;
                }
#else
                nNewCharIndex = (int32_t)(nStartCharBaseLen + i);
                break;
#endif
            }
            size_t nNewOffset = (size_t)nNewCharIndex - nStartCharBaseLen;
            if ((nNewOffset == (lineText.m_nLineTextLen - 1)) && (lineText.m_lineText.data()[nNewOffset] == L'\n')) {
                //If already pointing at a newline, jump to the next character (to avoid jumping from '\r' to '\n')
                if ((nNewOffset >= 1) && (lineText.m_lineText.data()[nNewOffset - 1] == L'\r')) {
                    nNewCharIndex += 1;
                }
            }
            break;
        }
    }
    if (nNewCharIndex == nCharIndex) {
        nNewCharIndex += 1;        
    }
    if (nNewCharIndex < 0) {
        nNewCharIndex = 0;
    }
    if (nNewCharIndex > nTextLength) {
        nNewCharIndex = nTextLength;
    }
    return nNewCharIndex;
}

int32_t RichEditData::GetPrevValidCharIndex(int32_t nCharIndex)
{
    ASSERT(nCharIndex >= 0);
    if (nCharIndex < 0) {
        return 0;
    }
    const int32_t nTextLength = (int32_t)GetTextLength();
    if (nTextLength < 1) {
        return 0;
    }
    if (nCharIndex > nTextLength) {
        return nTextLength ;
    }
    //Check and calculate character positions
    CheckCalcTextRects();

    int32_t nNewCharIndex = nCharIndex;
    size_t nTextLen = 0; //Total text length
    const size_t nLineCount = m_lineTextInfo.size();
    for (size_t nIndex = 0; nIndex < nLineCount; ++nIndex) {
        const RichTextLineInfo& lineText = *m_lineTextInfo[nIndex];
        CheckLineTextData(m_lineTextInfo, nIndex);
        nTextLen += lineText.m_nLineTextLen;
        if (nCharIndex < (int32_t)nTextLen) {
            const size_t nStartCharBaseLen = nTextLen - lineText.m_nLineTextLen;
            const size_t nStartCharLineOffset = (size_t)nCharIndex - nStartCharBaseLen;
            ASSERT(nStartCharLineOffset < lineText.m_nLineTextLen);
            //Search within this line
            int32_t i = (int32_t)nStartCharLineOffset - 1;
            while (i >= 0) {
#if defined(WCHAR_T_IS_UTF16)
                const uint16_t* src = (const uint16_t*)(lineText.m_lineText.data() + i);
                if (SkUTF16_IsHighSurrogate(*src)) {
                    ASSERT(SkUTF16_IsLowSurrogate(*(src + 1)));
                    nNewCharIndex = (int32_t)(nStartCharBaseLen + i);
                    break;
                }
                else if (SkUTF16_IsLowSurrogate(*src)) {
                    i -= 1;//Skip this character
                }
                else {
                    nNewCharIndex = (int32_t)(nStartCharBaseLen + i);
                    break;
                }
#else
                nNewCharIndex = (int32_t)(nStartCharBaseLen + i);
                break;
#endif
            }
            if ((nNewCharIndex == nCharIndex) && (i <= 0) && (nIndex >= 1)) {
                //Already at the start of the line; jump to the last character of the previous line
                const RichTextLineInfo& prevLineText = *m_lineTextInfo[nIndex - 1];
                ASSERT(prevLineText.m_nLineTextLen > 0);
                CheckLineTextData(m_lineTextInfo, nIndex - 1);
                if (prevLineText.m_nLineTextLen > 1) {
                    ASSERT(prevLineText.m_lineText.data()[prevLineText.m_nLineTextLen - 1] == L'\n');
                    if (prevLineText.m_lineText.data()[prevLineText.m_nLineTextLen - 2] == L'\r') {
                        nNewCharIndex = nCharIndex - 2; //Skip the two characters "\r\n"
                    }
                    else {
                        nNewCharIndex = nCharIndex - 1; //When there is only '\n', skip only this one character
                    }
                }
                else if (prevLineText.m_nLineTextLen == 1) {
                    nNewCharIndex = nCharIndex - 1; //Point to this character
                }
            }
            else {
                size_t nNewOffset = (size_t)nNewCharIndex - nStartCharBaseLen;
                if ((nNewOffset == (lineText.m_nLineTextLen - 1)) && (lineText.m_lineText.data()[nNewOffset] == L'\n')) {
                    //If already pointing at a newline, jump back to the preceding carriage return character
                    if ((nNewOffset >= 1) && (lineText.m_lineText.data()[nNewOffset - 1] == L'\r')) {
                        nNewCharIndex -= 1;
                    }
                }
            }
            break;
        }
        else if ((nCharIndex == (int32_t)nTextLen) && (lineText.m_nLineTextLen > 0)) {
            //Locate the line
            bool bLastChar = false;
            if ((nIndex == (nLineCount - 2)) && (m_lineTextInfo[nLineCount - 1]->m_nLineTextLen == 0)) {
                //Case where the last line is empty
                bLastChar = true;
            }
            else if (nIndex == (nLineCount - 1)) {
                //Last line
                bLastChar = true;
            }
            if (bLastChar) {
                //Locate the last character
                if (lineText.m_lineText.data()[lineText.m_nLineTextLen - 1] == '\n') {
                    if (lineText.m_nLineTextLen >= 2) {
                        if (lineText.m_lineText.data()[lineText.m_nLineTextLen - 2] == '\r') {
                            nNewCharIndex = nCharIndex - 2;
                        }
                        else {
                            nNewCharIndex = nCharIndex - 1;
                        }
                    }
                    else {
                        nNewCharIndex = nCharIndex - 1;
                    }
                }
                else {
                    nNewCharIndex = nCharIndex - 1;
                }
                if (nNewCharIndex != nCharIndex) {
                    break;
                }
            }
        }
    }
    if ((nNewCharIndex == nCharIndex) && (nNewCharIndex > 0)) {
        nNewCharIndex -= 1;
    }
    if (nNewCharIndex < 0) {
        nNewCharIndex = 0;
    }
    if (nNewCharIndex > nTextLength) {
        nNewCharIndex = nTextLength;
    }
    return nNewCharIndex;
}

bool RichEditData::IsSeperatorChar(std::wstring::value_type ch) const
{
    // Unicode standard: punctuation + whitespace + control characters
    return iswpunct(ch) || iswspace(ch) || iswcntrl(ch);
}

int32_t RichEditData::GetNextValidWordIndex(int32_t nCharIndex)
{
    ASSERT(nCharIndex >= 0);
    if (nCharIndex < 0) {
        return 0;
    }
    const int32_t nTextLength = (int32_t)GetTextLength();
    if (nTextLength < 1) {
        return 0;
    }
    if (nCharIndex > nTextLength) {
        return nTextLength;
    }
    //Check and calculate character positions
    CheckCalcTextRects();

    int32_t nNewCharIndex = nCharIndex;
    size_t nTextLen = 0; //Total text length
    const size_t nLineCount = m_lineTextInfo.size();
    for (size_t nIndex = 0; nIndex < nLineCount; ++nIndex) {
        const RichTextLineInfo& lineText = *m_lineTextInfo[nIndex];
        CheckLineTextData(m_lineTextInfo, nIndex);
        nTextLen += lineText.m_nLineTextLen;
        if (nCharIndex < (int32_t)nTextLen) {
            const size_t nStartCharBaseLen = nTextLen - lineText.m_nLineTextLen;
            const size_t nStartCharLineOffset = (size_t)nCharIndex - nStartCharBaseLen;
            ASSERT(nStartCharLineOffset < lineText.m_nLineTextLen);
            //Search within this line until a separator (space, punctuation, etc.) is found
            size_t i = nStartCharLineOffset + 1;
            bool bFoundBlank = lineText.m_lineText.data()[nStartCharLineOffset] == L' ';
            while (i < lineText.m_nLineTextLen) {
                //If it is a space, skip all consecutive spaces
                while ((i < lineText.m_nLineTextLen) && lineText.m_lineText.data()[i] == L' ') {
                    bFoundBlank = true;
                    ++i;
                }
                if (i >= lineText.m_nLineTextLen) {
                    //Already at the end of the line
                    nNewCharIndex = (int32_t)(nStartCharBaseLen + lineText.m_nLineTextLen - 1);
                    break;
                }
                if (bFoundBlank) {
                    //When there are spaces, stop at the character after the spaces
                    nNewCharIndex = (int32_t)(nStartCharBaseLen + i);
                    break;
                }
                if (IsSeperatorChar(lineText.m_lineText.data()[nStartCharLineOffset]) ||
                    IsSeperatorChar(lineText.m_lineText.data()[i])) {
                    //The current character is a separator; stop
                    nNewCharIndex = (int32_t)(nStartCharBaseLen + i);
                    break;
                }
#if defined(WCHAR_T_IS_UTF16)
                const uint16_t* src = (const uint16_t*)(lineText.m_lineText.data() + i);
                if (SkUTF16_IsHighSurrogate(*src)) {
                    ASSERT(SkUTF16_IsLowSurrogate(*(src + 1)));
                    i += 2;//Skip this double-byte character
                }
                else {
                    i += 1;//Skip this character
                }
#else
                i += 1;//Skip this character
#endif
            }
            size_t nNewOffset = (size_t)nNewCharIndex - nStartCharBaseLen;
            if ((nNewOffset == (lineText.m_nLineTextLen - 1)) && (lineText.m_lineText.data()[nNewOffset] == L'\n')) {
                //If already pointing at a newline, jump to the next character (to avoid jumping from '\r' to '\n')
                if ((nNewOffset >= 1) && (lineText.m_lineText.data()[nNewOffset - 1] == L'\r')) {
                    nNewCharIndex += 1;
                }
            }
            break;
        }
    }
    if (nNewCharIndex == nCharIndex) {
        nNewCharIndex += 1;
    }
    if (nNewCharIndex < 0) {
        nNewCharIndex = 0;
    }
    if (nNewCharIndex > nTextLength) {
        nNewCharIndex = nTextLength;
    }
    return nNewCharIndex;
}

int32_t RichEditData::GetPrevValidWordIndex(int32_t nCharIndex)
{
    ASSERT(nCharIndex >= 0);
    if (nCharIndex < 0) {
        return 0;
    }
    const int32_t nTextLength = (int32_t)GetTextLength();
    if (nTextLength < 1) {
        return 0;
    }
    if (nCharIndex > nTextLength) {
        return nTextLength;
    }
    //Check and calculate character positions
    CheckCalcTextRects();

    int32_t nNewCharIndex = nCharIndex;
    size_t nTextLen = 0; //Total text length
    const size_t nLineCount = m_lineTextInfo.size();
    for (size_t nIndex = 0; nIndex < nLineCount; ++nIndex) {
        const RichTextLineInfo& lineText = *m_lineTextInfo[nIndex];
        CheckLineTextData(m_lineTextInfo, nIndex);
        nTextLen += lineText.m_nLineTextLen;
        if (nCharIndex < (int32_t)nTextLen) {
            const size_t nStartCharBaseLen = nTextLen - lineText.m_nLineTextLen;
            const size_t nStartCharLineOffset = (size_t)nCharIndex - nStartCharBaseLen;
            ASSERT(nStartCharLineOffset < lineText.m_nLineTextLen);
            //Search within this line
            int32_t i = (int32_t)nStartCharLineOffset - 1;            
            bool bFoundBlank = lineText.m_lineText.data()[nStartCharLineOffset] == L' ';
            while (i >= 0) {
                //Skip consecutive spaces
                while ((i >= 0) && (lineText.m_lineText.data()[i] == L' ')) {
                    bFoundBlank = true;
                    i -= 1;//Skip this character
                }

#if defined(WCHAR_T_IS_UTF16)
                if (i > 0) {
                    const uint16_t* src = (const uint16_t*)(lineText.m_lineText.data() + i);
                    if (SkUTF16_IsLowSurrogate(*src)) {
                        i -= 1;//Skip the low surrogate
                    }
                }
#endif

                if (i <= 0) {
                    //Already at the start of the line
                    nNewCharIndex = (int32_t)nStartCharBaseLen;
                    break;
                }

                if (bFoundBlank) {
                    //When there are spaces, stop at the character before the spaces, excluding that character
                    nNewCharIndex = (int32_t)(nStartCharBaseLen + i + 1);
                    break;
                }

                if (IsSeperatorChar(lineText.m_lineText.data()[i])) {
                    //The current character is a separator; stop, excluding the separator character itself
                    nNewCharIndex = (int32_t)(nStartCharBaseLen + i + 1);
                    break;
                }
            
                i -= 1;//Skip this character
            }
            if ((nNewCharIndex == nCharIndex) && (i <= 0) && (nIndex >= 1)) {
                //Already at the start of the line; jump to the last character of the previous line
                const RichTextLineInfo& prevLineText = *m_lineTextInfo[nIndex - 1];
                CheckLineTextData(m_lineTextInfo, nIndex - 1);
                if (prevLineText.m_nLineTextLen > 1) {
                    ASSERT(prevLineText.m_lineText.data()[prevLineText.m_nLineTextLen - 1] == L'\n');
                    if (prevLineText.m_lineText.data()[prevLineText.m_nLineTextLen - 2] == L'\r') {
                        nNewCharIndex = nCharIndex - 2; //Skip the two characters "\r\n"
                    }
                    else {
                        nNewCharIndex = nCharIndex - 1; //When there is only '\n', skip only this one character
                    }
                }
                else if (prevLineText.m_nLineTextLen == 1) {
                    nNewCharIndex = nCharIndex - 1; //Point to this character
                }
            }
            else {
                size_t nNewOffset = (size_t)nNewCharIndex - nStartCharBaseLen;
                if ((nNewOffset == (lineText.m_nLineTextLen - 1)) && (lineText.m_lineText.data()[nNewOffset] == L'\n')) {
                    //If already pointing at a newline, jump back to the preceding carriage return character
                    if ((nNewOffset >= 1) && (lineText.m_lineText.data()[nNewOffset - 1] == L'\r')) {
                        nNewCharIndex -= 1;
                    }
                }
            }
            break;
        }
    }
    if ((nNewCharIndex == nCharIndex) && (nNewCharIndex > 0)) {
        nNewCharIndex -= 1;
    }
    if (nNewCharIndex < 0) {
        nNewCharIndex = 0;
    }
    if (nNewCharIndex > nTextLength) {
        nNewCharIndex = nTextLength;
    }
    return nNewCharIndex;
}

bool RichEditData::GetCurrentWordIndex(int32_t nCharIndex, int32_t& nWordStartIndex, int32_t& nWordEndIndex)
{
    nWordStartIndex = -1;
    nWordEndIndex = -1;
    ASSERT(nCharIndex >= 0);
    if (nCharIndex < 0) {
        return false;
    }
    const int32_t nTextLength = (int32_t)GetTextLength();
    if (nTextLength < 1) {
        return false;
    }
    if (nCharIndex > nTextLength) {
        return false;
    }
    //Check and calculate character positions
    CheckCalcTextRects();

    size_t nTextLen = 0; //Total text length
    const size_t nLineCount = m_lineTextInfo.size();
    for (size_t nIndex = 0; nIndex < nLineCount; ++nIndex) {
        const RichTextLineInfo& lineText = *m_lineTextInfo[nIndex];
        CheckLineTextData(m_lineTextInfo, nIndex);
        nTextLen += lineText.m_nLineTextLen;
        if (nCharIndex < (int32_t)nTextLen) {
            const size_t nStartCharBaseLen = nTextLen - lineText.m_nLineTextLen;
            const size_t nStartCharLineOffset = (size_t)nCharIndex - nStartCharBaseLen;
            ASSERT(nStartCharLineOffset < lineText.m_nLineTextLen);

            if (IsSeperatorChar(lineText.m_lineText.data()[nStartCharLineOffset])) {
                //The current character is a separator; select this separator
                nWordStartIndex = (int32_t)(nStartCharBaseLen + nStartCharLineOffset);
                nWordEndIndex = (int32_t)(nStartCharBaseLen + nStartCharLineOffset + 1);
                break;
            }
            else if (lineText.m_lineText.data()[nStartCharLineOffset] == L' ') {
                //The current character is a space; select consecutive spaces
                size_t i = nStartCharLineOffset + 1;
                while (i < lineText.m_nLineTextLen) {
                    if (lineText.m_lineText.data()[i] == L' ') {
                        ++i;
                        continue;
                    }
                    nWordEndIndex = (int32_t)(nStartCharBaseLen + i);
                    break;
                }
                int32_t j = (int32_t)nStartCharLineOffset - 1;
                while (j >= 0) {
                    if (lineText.m_lineText.data()[j] == L' ') {
                        --j;
                        continue;
                    }
                    nWordStartIndex = (int32_t)(nStartCharBaseLen + j + 1);
                    break;
                }
                if ((nWordEndIndex != -1)) {
                    if (j < 0) {
                        nWordStartIndex = (int32_t)nStartCharBaseLen;
                    }
                }
                if ((nWordStartIndex != -1) && (nWordEndIndex != -1)) {
                    break;
                }
            }

            //Locate the end character: move forward until a separator (space, punctuation, etc.) is found
            size_t i = nStartCharLineOffset + 1;
            while (i < lineText.m_nLineTextLen) {
                if (IsSeperatorChar(lineText.m_lineText.data()[nStartCharLineOffset]) ||
                    IsSeperatorChar(lineText.m_lineText.data()[i]) ||
                    (lineText.m_lineText.data()[nStartCharLineOffset] == L' ') ||
                    (lineText.m_lineText.data()[i] == L' ')) {
                    //The current character is a separator; stop
                    nWordEndIndex = (int32_t)(nStartCharBaseLen + i);
                    break;
                }
#if defined(WCHAR_T_IS_UTF16)
                const uint16_t* src = (const uint16_t*)(lineText.m_lineText.data() + i);
                if (SkUTF16_IsHighSurrogate(*src)) {
                    ASSERT(SkUTF16_IsLowSurrogate(*(src + 1)));
                    i += 2;//Skip this double-byte character
                }
                else {
                    i += 1;//Skip this character
                }
#else
                i += 1;//Skip this character
#endif
            }
            if (nWordEndIndex == -1) {
                nWordEndIndex = (int32_t)lineText.m_nLineTextLen;
            }

            //Locate the start character: move backward until a separator (space, punctuation, etc.) is found
            int32_t j = (int32_t)nStartCharLineOffset - 1;
            while (j >= 0) {
                if (IsSeperatorChar(lineText.m_lineText.data()[j]) || (lineText.m_lineText.data()[j] == ' ')) {
                    //The current character is a separator; stop, excluding the separator character itself
                    nWordStartIndex = (int32_t)(nStartCharBaseLen + j + 1);
                    break;
                }
                j -= 1;//Skip this character
            }
            if (nWordStartIndex == -1) {
                nWordStartIndex = (int32_t)nStartCharBaseLen;
            }
            break;
        }
    }
    return (nWordEndIndex > nWordStartIndex) && (nWordStartIndex >= 0) && (nWordEndIndex >= 0);
}

int32_t RichEditData::GetRowStartCharIndex(int32_t nCharIndex)
{
    ASSERT(nCharIndex >= 0);
    if (nCharIndex < 0) {
        return 0;
    }
    const int32_t nTextLength = (int32_t)GetTextLength();
    if (nTextLength < 1) {
        return 0;
    }
    if (nCharIndex > nTextLength) {
        return nTextLength;
    }
    //Check and calculate character positions
    CheckCalcTextRects();

    int32_t nNewCharIndex = nCharIndex;
    size_t nTextLen = 0; //Total text length
    const size_t nLineCount = m_lineTextInfo.size();
    for (size_t nIndex = 0; nIndex < nLineCount; ++nIndex) {
        const RichTextLineInfo& lineText = *m_lineTextInfo[nIndex];
        CheckLineTextData(m_lineTextInfo, nIndex);
        nTextLen += lineText.m_nLineTextLen;
        if (nCharIndex < (int32_t)nTextLen) {
            //Search within this line
            nNewCharIndex = (int32_t)nTextLen - lineText.m_nLineTextLen;
            break;
        }
    }
    if (nNewCharIndex < 0) {
        nNewCharIndex = 0;
    }
    if (nNewCharIndex > nTextLength) {
        nNewCharIndex = nTextLength;
    }
    return nNewCharIndex;
}

int32_t RichEditData::GetRowEndCharIndex(int32_t nCharIndex)
{
    ASSERT(nCharIndex >= 0);
    if (nCharIndex < 0) {
        return 0;
    }
    const int32_t nTextLength = (int32_t)GetTextLength();
    if (nTextLength < 1) {
        return 0;
    }
    if (nCharIndex > nTextLength) {
        return nTextLength;
    }
    //Check and calculate character positions
    CheckCalcTextRects();

    int32_t nNewCharIndex = nCharIndex;
    size_t nTextLen = 0; //Total text length
    const size_t nLineCount = m_lineTextInfo.size();
    for (size_t nIndex = 0; nIndex < nLineCount; ++nIndex) {
        const RichTextLineInfo& lineText = *m_lineTextInfo[nIndex];
        CheckLineTextData(m_lineTextInfo, nIndex);
        nTextLen += lineText.m_nLineTextLen;
        if (nCharIndex < (int32_t)nTextLen) {
            //Search within this line
            const size_t nStartCharBaseLen = nTextLen - lineText.m_nLineTextLen;
            nNewCharIndex = (int32_t)(nTextLen - 1);
            const size_t nNewOffset = (size_t)nNewCharIndex - nStartCharBaseLen;
            const bool bHasLineBreak = (nNewOffset < lineText.m_nLineTextLen) &&
                                       ((lineText.m_lineText.data()[nNewOffset] == L'\n') ||
                                        (lineText.m_lineText.data()[nNewOffset] == L'\r'));
            if (!bHasLineBreak) {
                //The last line has no newline: the line end is after the last character, and the caret can rest there
                nNewCharIndex += 1;
            }
            else if (lineText.m_lineText.data()[nNewOffset] == L'\n') {
                //If already pointing at a newline, jump back to the preceding carriage return '\r'
                if ((nNewOffset >= 1) && (lineText.m_lineText.data()[nNewOffset - 1] == L'\r')) {
                    nNewCharIndex -= 1;
                }
            }
            break;
        }
    }
    if (nNewCharIndex < 0) {
        nNewCharIndex = 0;
    }
    if (nNewCharIndex > nTextLength) {
        nNewCharIndex = nTextLength;
    }
    return nNewCharIndex;
}

int32_t RichEditData::GetVisualRowStartCharIndex(int32_t nCharIndex)
{
    ASSERT(nCharIndex >= 0);
    if (nCharIndex < 0) {
        return 0;
    }
    const int32_t nTextLength = (int32_t)GetTextLength();
    if (nTextLength < 1) {
        return 0;
    }
    if (nCharIndex > nTextLength) {
        nCharIndex = nTextLength;
    }
    //Check and calculate character positions
    CheckCalcTextRects();

    size_t nStartCharRowOffset = 0;
    const RichTextRowInfo* pRowInfo = GetCharRowInfo(nCharIndex, nStartCharRowOffset);
    if (pRowInfo == nullptr) {
        return GetRowStartCharIndex(nCharIndex);
    }
    const size_t nStartIndex = GetRowInfoStartIndex(pRowInfo);
    if (nStartIndex == (size_t)-1) {
        return GetRowStartCharIndex(nCharIndex);
    }
    return (int32_t)nStartIndex;
}

int32_t RichEditData::GetVisualRowEndCharIndex(int32_t nCharIndex)
{
    ASSERT(nCharIndex >= 0);
    if (nCharIndex < 0) {
        return 0;
    }
    const int32_t nTextLength = (int32_t)GetTextLength();
    if (nTextLength < 1) {
        return 0;
    }
    if (nCharIndex > nTextLength) {
        nCharIndex = nTextLength;
    }
    //Check and calculate character positions
    CheckCalcTextRects();

    size_t nStartCharRowOffset = 0;
    const RichTextRowInfo* pRowInfo = GetCharRowInfo(nCharIndex, nStartCharRowOffset);
    if (pRowInfo == nullptr) {
        return GetRowEndCharIndex(nCharIndex);
    }
    const size_t nStartIndex = GetRowInfoStartIndex(pRowInfo);
    if (nStartIndex == (size_t)-1) {
        return GetRowEndCharIndex(nCharIndex);
    }
    const size_t nCharCount = pRowInfo->m_charInfo.CharCount();
    int32_t nEndIndex = (int32_t)(nStartIndex + nCharCount);
    if ((nCharCount >= 1) && pRowInfo->m_charInfo.IsNewLine(nCharCount - 1)) {
        //This visual line ends with a newline (hard break): the caret stops before the newline
        nEndIndex -= 1;
        if ((nCharCount >= 2) && pRowInfo->m_charInfo.IsReturn(nCharCount - 2)) {
            nEndIndex -= 1;
        }
    }
    if (nEndIndex < 0) {
        nEndIndex = 0;
    }
    if (nEndIndex > nTextLength) {
        nEndIndex = nTextLength;
    }
    return nEndIndex;
}

bool RichEditData::IsSoftWrapRowStartCharIndex(int32_t nCharIndex)
{
    const int32_t nTextLength = (int32_t)GetTextLength();
    if ((nCharIndex <= 0) || (nCharIndex >= nTextLength)) {
        return false;
    }
    //Check and calculate character positions
    CheckCalcTextRects();

    size_t nLineNumber = 0;
    size_t nLineRowIndex = 0;
    size_t nStartCharRowOffset = 0;
    if (!GetCharLineRowIndex(nCharIndex, nLineNumber, nLineRowIndex, nStartCharRowOffset)) {
        return false;
    }
    //Not the first logical line in the physical line, and located at the start of that logical line
    return (nLineRowIndex > 0) && (nStartCharRowOffset == 0);
}

UiPoint RichEditData::CaretPosFromVisualRowEnd(int32_t nCharIndex)
{
    //Check and calculate character positions
    CheckCalcTextRects();

    if ((nCharIndex <= 0) || m_lineTextInfo.empty()) {
        return CaretPosFromChar(nCharIndex);
    }

    UiPoint cursorPos;
    size_t nStartCharRowOffset = 0;
    const RichTextRowInfo* pRowInfo = GetCharRowInfo(nCharIndex - 1, nStartCharRowOffset);
    if (pRowInfo == nullptr) {
        return CaretPosFromChar(nCharIndex);
    }
    const RichTextRowInfo& rowInfo = *pRowInfo;
    cursorPos.y = (int32_t)rowInfo.m_rowRect.top;
    cursorPos.x = (int32_t)ui::CEILF(rowInfo.m_rowRect.left + rowInfo.m_charInfo.CharX(rowInfo.m_charInfo.CharCount()));

    //Convert to external coordinates
    ConvertToExternal(cursorPos);
    return cursorPos;
}

int32_t RichEditData::GetCharWidthValue(int32_t nCharIndex)
{
    //Check and calculate character positions
    CheckCalcTextRects();

    int32_t nCharWidth = 0;
    size_t nStartCharRowOffset = 0;
    const RichTextRowInfo* spRowInfo = GetCharRowInfo(nCharIndex, nStartCharRowOffset);
    if (spRowInfo != nullptr) {
        const RichTextRowInfo& rowInfo = *spRowInfo;
        ASSERT(nStartCharRowOffset <= rowInfo.m_charInfo.CharCount());
        if (nStartCharRowOffset < rowInfo.m_charInfo.CharCount()) {
            nCharWidth = (int32_t)ui::CEILF(rowInfo.m_charInfo.CharWidth(nStartCharRowOffset));
        }
    }
    return nCharWidth;
}

void RichEditData::GetCharRangeRects(int32_t nStartChar, int32_t nEndChar, std::map<int32_t, UiRectF>& rowTextRectFs)
{
    rowTextRectFs.clear();
    const int32_t nTextLength = (int32_t)GetTextLength();
    if (nTextLength == 0) {
        return;
    }

    //Check and calculate character positions
    CheckCalcTextRects();

    if ((nStartChar < 0) || (nStartChar >= nTextLength) || (nEndChar <= nStartChar) || (nEndChar > nTextLength)) {
        return;
    }

    bool bEnd = false;
    int32_t nCurrentRowIndex = 0; //Logical line number
    int32_t nEndRowIndex = -1;
    int32_t nStartRowIndex = -1;

    size_t nRowStartCharIndex = 0;//Index of the starting character in each line
    size_t nTextLen = 0; //Total text length
    size_t nRowTextLen = 0; //Total length of logical lines in the physical line
    const RichTextLineInfoList& lineTextInfoList = m_lineTextInfo;
    const size_t nLineCount = lineTextInfoList.size();
    for (size_t nLineIndex = 0; nLineIndex < nLineCount; ++nLineIndex) {
        ASSERT(lineTextInfoList[nLineIndex] != nullptr);
        const RichTextLineInfo& lineTextInfo = *lineTextInfoList[nLineIndex];
        CheckLineTextData(lineTextInfoList, nLineIndex);
        nRowTextLen = 0;
        const size_t nRowCount = lineTextInfo.m_rowInfo.size();
        for (size_t nRow = 0; nRow < nRowCount; ++nRow) {
            nRowStartCharIndex = nTextLen + nRowTextLen;
            const RichTextRowInfo& rowInfo = lineTextInfo.m_rowInfo[nRow];

            nEndRowIndex = (int32_t)(nRowStartCharIndex + rowInfo.m_charInfo.CharCount());
            bool bFirstLine = (nStartChar >= (int32_t)nRowStartCharIndex) && (nStartChar < nEndRowIndex);
            bool bLastLine = (nEndChar >= (int32_t)nRowStartCharIndex) && (nEndChar < nEndRowIndex);

            if (bFirstLine && bLastLine) {
                //The first and last lines are the same line
                UiRectF rowRectF = rowInfo.m_rowRect;
                const size_t nStartCharIndex = (size_t)nStartChar - nRowStartCharIndex;
                const size_t nEndCharIndex = (size_t)nEndChar - nRowStartCharIndex;
                //Non-drawing characters and newline characters have width 0, so the character's x offset can be used directly to locate the selection boundary
                rowRectF.left = rowInfo.m_rowRect.left + rowInfo.m_charInfo.CharX(nStartCharIndex);
                rowRectF.right = rowInfo.m_rowRect.left + rowInfo.m_charInfo.CharX(nEndCharIndex);
                UiRectF& destRowRect = rowTextRectFs[nCurrentRowIndex];
                if (destRowRect.IsZero()) {
                    destRowRect = rowRectF;
                }
                else {
                    UnionRectF(destRowRect, rowRectF);
                }
                bEnd = true;
                break;
            }
            else if (bFirstLine) {
                //First line: select to the end of the line
                nStartRowIndex = nCurrentRowIndex;
                UiRectF rowRectF = rowInfo.m_rowRect;
                const size_t nStartCharIndex = (size_t)nStartChar - nRowStartCharIndex;
                rowRectF.left = rowInfo.m_rowRect.left + rowInfo.m_charInfo.CharX(nStartCharIndex);
                rowRectF.right = rowInfo.m_rowRect.right;
                UiRectF& destRowRect = rowTextRectFs[nCurrentRowIndex];
                if (destRowRect.IsZero()) {
                    destRowRect = rowRectF;
                }
                else {
                    UnionRectF(destRowRect, rowRectF);
                }
            }
            else if (bLastLine) {
                //Last line: select to the start of the line
                UiRectF rowRectF = rowInfo.m_rowRect;
                const size_t nEndCharIndex = (size_t)nEndChar - nRowStartCharIndex;
                rowRectF.right = rowInfo.m_rowRect.left + rowInfo.m_charInfo.CharX(nEndCharIndex);
                UiRectF& destRowRect = rowTextRectFs[nCurrentRowIndex];
                if (destRowRect.IsZero()) {
                    destRowRect = rowRectF;
                }
                else {
                    UnionRectF(destRowRect, rowRectF);
                }
                bEnd = true;
                break;
            }
            else if ((nStartRowIndex >= 0) && (nCurrentRowIndex > (int32_t)nStartRowIndex)) {
                //Middle line
                const UiRectF& rowRectF = rowInfo.m_rowRect;
                UiRectF& destRowRect = rowTextRectFs[nCurrentRowIndex];
                if (destRowRect.IsZero()) {
                    destRowRect = rowRectF;
                }
                else {
                    UnionRectF(destRowRect, rowRectF);
                }
            }            

            nRowTextLen += rowInfo.m_charInfo.CharCount();
            ++nCurrentRowIndex; //Increment logical line number
        }
        nTextLen += lineTextInfo.m_nLineTextLen;
        if (bEnd) {
            break;//Already ended
        }
    }

    //Convert to external coordinates
    for (auto iter = rowTextRectFs.begin(); iter != rowTextRectFs.end(); ++iter) {
        UiRectF& rowRect = iter->second;
        ConvertToExternal(rowRect);
    }
}

const UiPoint& RichEditData::ConvertToExternal(UiPoint& pt) const
{
    UiRect rc = m_pRichText->GetRichTextDrawRect();
    pt.Offset(rc.left, rc.top);
    pt.Offset(-m_szScrollOffset.cx, -m_szScrollOffset.cy);
    return pt;
}

const UiRect& RichEditData::ConvertToExternal(UiRect& rect) const
{
    UiRect rc = m_pRichText->GetRichTextDrawRect();
    rect.Offset(rc.left, rc.top);
    rect.Offset(-m_szScrollOffset.cx, -m_szScrollOffset.cy);
    return rect;
}

const UiRectF& RichEditData::ConvertToExternal(UiRectF& rect) const
{
    UiRect rc = m_pRichText->GetRichTextDrawRect();
    rect.Offset((float)rc.left, (float)rc.top);
    rect.Offset(-(float)m_szScrollOffset.cx, -(float)m_szScrollOffset.cy);
    return rect;
}

const UiPoint& RichEditData::ConvertToInternal(UiPoint& pt) const
{
    UiRect rc = m_pRichText->GetRichTextDrawRect();
    pt.Offset(-rc.left, -rc.top);
    pt.Offset(m_szScrollOffset.cx, m_szScrollOffset.cy);
    return pt;
}

const UiRect& RichEditData::ConvertToInternal(UiRect& rect) const
{
    UiRect rc = m_pRichText->GetRichTextDrawRect();
    rect.Offset(-rc.left, -rc.top);
    rect.Offset(m_szScrollOffset.cx, m_szScrollOffset.cy);
    return rect;
}

void RichEditData::SetCacheDirty(bool bDirty)
{
    m_bCacheDirty = bDirty;
}

void RichEditData::SetDrawRichTextCache(const std::shared_ptr<DrawRichTextCache>& spDrawRichTextCache)
{
    m_spDrawRichTextCache = spDrawRichTextCache;
    if (m_spDrawRichTextCache == nullptr) {
        m_nDrawCacheFirstLine = 0;
        m_nDrawCacheLineCount = 0;
    }
}

const std::shared_ptr<DrawRichTextCache>& RichEditData::GetDrawRichTextCache() const
{
    return m_spDrawRichTextCache;
}

void RichEditData::ClearDrawRichTextCache()
{
    m_spDrawRichTextCache.reset();
    m_nDrawCacheFirstLine = 0;
    m_nDrawCacheLineCount = 0;
}

void RichEditData::SetDrawRichTextCacheRange(size_t nFirstLine, size_t nLineCount)
{
    m_nDrawCacheFirstLine = nFirstLine;
    m_nDrawCacheLineCount = nLineCount;
}

bool RichEditData::IsDrawRichTextCacheRangeMatched(size_t nFirstLine, size_t nLineCount) const
{
    return (m_spDrawRichTextCache != nullptr) &&
           (m_nDrawCacheFirstLine == nFirstLine) &&
           (m_nDrawCacheLineCount == nLineCount);
}

void RichEditData::UpdateLineIndexData(size_t nStartLine)
{
    const size_t nLineCount = m_lineTextInfo.size();

    //After the line count changes, previous index data may be incomplete; recalculate from the beginning
    if ((m_lineRowBeginIndex.size() != (nLineCount + 1)) || (m_lineTop.size() != nLineCount)) {
        nStartLine = 0;
    }
    m_lineRowBeginIndex.resize(nLineCount + 1);
    m_lineTop.resize(nLineCount);
    if (nStartLine > nLineCount) {
        nStartLine = nLineCount;
    }
    if (nStartLine == 0) {
        m_lineRowBeginIndex[0] = 0;
    }
    //Whether the line rectangle already includes the vertical alignment offset
    const int32_t nRowOffsetY = m_bTextRectYOffsetUpdated ? GetTextRectOfssetY() : 0;
    for (size_t nLine = nStartLine; nLine < nLineCount; ++nLine) {
        const RichTextLineInfo* pLineInfo = m_lineTextInfo[nLine].get();
        size_t nRowCount = 0;
        int32_t nLineTop = (nLine > 0) ? m_lineTop[nLine - 1] : 0;
        if (pLineInfo != nullptr) {
            nRowCount = pLineInfo->m_rowInfo.size();
            if (nRowCount > 0) {
                nLineTop = (int32_t)pLineInfo->m_rowInfo[0].m_rowRect.top - nRowOffsetY;
            }
        }
        m_lineTop[nLine] = nLineTop;
        m_lineRowBeginIndex[nLine + 1] = m_lineRowBeginIndex[nLine] + (uint32_t)nRowCount;
    }
}

bool RichEditData::GetVisibleLineRange(const UiRect& rcDrawText, const UiSize& szScrollOffset, RichTextVisibleRange& range) const
{
    range = RichTextVisibleRange();
    const size_t nLineCount = m_lineTextInfo.size();
    if ((nLineCount == 0) || (m_lineTop.size() != nLineCount) || (m_lineRowBeginIndex.size() != (nLineCount + 1))) {
        //Line index data is not ready yet
        return false;
    }
    const int32_t nViewHeight = (int32_t)rcDrawText.Height();
    if (nViewHeight <= 0) {
        return false;
    }

    //Prefetch one screen above and below to avoid rebuilding the draw cache frequently while scrolling
    const int32_t nWindowTop = szScrollOffset.cy - nViewHeight;
    const int32_t nWindowBottom = szScrollOffset.cy + 2 * nViewHeight;

    //Find the first line with top >= window top; its previous line may cross the window top (needs to be included)
    size_t nFirstLine = (size_t)(std::lower_bound(m_lineTop.begin(), m_lineTop.end(), nWindowTop) - m_lineTop.begin());
    if (nFirstLine > 0) {
        --nFirstLine;
    }
    //Find the first line with top > window bottom; its previous line is the last line to build
    size_t nLastLine = (size_t)(std::upper_bound(m_lineTop.begin(), m_lineTop.end(), nWindowBottom) - m_lineTop.begin());
    if (nLastLine > 0) {
        --nLastLine;
    }
    if (nLastLine < nFirstLine) {
        nLastLine = nFirstLine;
    }
    if (nLastLine >= nLineCount) {
        nLastLine = nLineCount - 1;
    }

    range.m_nFirstLine = nFirstLine;
    range.m_nLastLine = nLastLine;
    range.m_nFirstRowIndex = m_lineRowBeginIndex[nFirstLine];
    range.m_nFirstLineTop = m_lineTop[nFirstLine];
    range.m_nTotalRowCount = m_lineRowBeginIndex[nLineCount];

    //Bottom coordinate of the content in the build range
    if ((nLastLine + 1) < nLineCount) {
        range.m_nBottom = m_lineTop[nLastLine + 1];
    }
    else {
        const RichTextLineInfo* pLastLineInfo = m_lineTextInfo[nLineCount - 1].get();
        const int32_t nRowOffsetY = m_bTextRectYOffsetUpdated ? GetTextRectOfssetY() : 0;
        if ((pLastLineInfo != nullptr) && !pLastLineInfo->m_rowInfo.empty()) {
            range.m_nBottom = (int32_t)pLastLineInfo->m_rowInfo.back().m_rowRect.bottom - nRowOffsetY;
        }
        else {
            range.m_nBottom = m_lineTop[nLineCount - 1] + nViewHeight;
        }
    }
    if (range.m_nBottom <= range.m_nFirstLineTop) {
        range.m_nBottom = range.m_nFirstLineTop + nViewHeight;
    }
    return true;
}

void RichEditData::SetUndoLimit(uint32_t nUndoLimit)
{
    if (m_nUndoLimit != nUndoLimit) {
        m_nUndoLimit = nUndoLimit;
        m_redoList.clear();
        while (!m_undoList.empty() && (m_undoList.size() > m_nUndoLimit)) {
            m_undoList.pop_front();
        }
    }
}

uint32_t RichEditData::GetUndoLimit() const
{
    return m_nUndoLimit;
}

void RichEditData::ClearUndoList()
{
    m_undoList.clear();
    m_redoList.clear();
    m_bLastUndoCanMerge = false;
}

void RichEditData::EmptyUndoBuffer()
{
    ClearUndoList();
}

void RichEditData::AddToUndoList(int32_t nStartChar, const std::wstring& newText, const std::wstring& oldText, bool bMergeUndo)
{
    ASSERT(nStartChar >= 0);
    if (nStartChar < 0) {
        return;
    }
    if (m_nUndoLimit == 0) {
        //Disable feature
        return;
    }

    //For consecutive input or deletion, merge with the previous undo record to avoid character-by-character undo
    if (bMergeUndo && m_bLastUndoCanMerge && !m_undoList.empty()) {
        TUndoData& lastUndoData = m_undoList.back();
        const int32_t nLastStartChar = lastUndoData.m_nStartChar;
        const int32_t nLastNewTextLen = (int32_t)lastUndoData.m_newText.size();
        if (lastUndoData.m_oldText.empty() && oldText.empty()) {
            //Consecutive insertion: new text immediately follows the previously inserted text
            if ((newText.find_first_of(L"\r\n") == std::wstring::npos) &&
                (nStartChar == nLastStartChar + nLastNewTextLen)) {
                lastUndoData.m_newText += newText;
                m_redoList.clear();
                return;
            }
        }
        else if (newText.empty() && lastUndoData.m_newText.empty()) {
            //Consecutive deletion
            if (nStartChar + (int32_t)oldText.size() == nLastStartChar) {
                //Delete backward (Backspace): undo record expands left
                lastUndoData.m_nStartChar = nStartChar;
                lastUndoData.m_oldText = oldText + lastUndoData.m_oldText;
                m_redoList.clear();
                return;
            }
            if (nStartChar == nLastStartChar) {
                //Delete forward (Delete): undo record expands right
                lastUndoData.m_oldText += oldText;
                m_redoList.clear();
                return;
            }
        }
    }

    TUndoData undoData;
    undoData.m_nStartChar = nStartChar;
    undoData.m_newText = newText;
    undoData.m_oldText = oldText;

    while (!m_undoList.empty() && (m_undoList.size() >= m_nUndoLimit)) {
        m_undoList.pop_front();
    }

    //Add to the end of the Undo list
    m_undoList.emplace_back(std::move(undoData));

    //Only pure insertion (without newlines) or pure deletion records allow subsequent records to merge with them
    m_bLastUndoCanMerge = bMergeUndo &&
        ((oldText.empty() && !newText.empty() && (newText.find_first_of(L"\r\n") == std::wstring::npos)) ||
         (newText.empty() && !oldText.empty()));

    //After each Undo addition, clear the Redo list
    m_redoList.clear();
}

bool RichEditData::CanUndo() const
{
    return !m_undoList.empty();
}

bool RichEditData::Undo(int32_t& nEndCharIndex)
{
    //Check and calculate character positions
    CheckCalcTextRects();

    nEndCharIndex = -1;
    if (m_undoList.empty()) {
        return false;
    }

    //Take data from the end of the Undo list without modifying the list yet:
    //Move to the Redo list only after the text replacement succeeds, to avoid the undo chain becoming inconsistent with the text on failure
    const TUndoData undoData = m_undoList.back();
    const int32_t nStartChar = undoData.m_nStartChar;
    const int32_t nOldEndChar = nStartChar + (int32_t)undoData.m_newText.size();
    if (!ReplaceText(nStartChar, nOldEndChar, undoData.m_oldText, false, false)) {
        return false;
    }

    //Replacement succeeded; migrate from the Undo list to the Redo list
    m_undoList.pop_back();
    m_redoList.push_back(undoData);
    //Input after undo should start a new undo record and not merge with records before undo
    m_bLastUndoCanMerge = false;

    nEndCharIndex = nStartChar + (int32_t)undoData.m_oldText.size();
    return true;
}

bool RichEditData::CanRedo() const
{
    return !m_redoList.empty();
}

bool RichEditData::Redo(int32_t& nEndCharIndex)
{
    //Check and calculate character positions
    CheckCalcTextRects();

    nEndCharIndex = -1;
    if (m_redoList.empty()) {
        return false;
    }

    //Take data from the end of the Redo list without modifying the list yet:
    //Move to the Undo list only after the text replacement succeeds, to avoid the undo chain becoming inconsistent with the text on failure
    const TUndoData redoData = m_redoList.back();
    const int32_t nStartChar = redoData.m_nStartChar;
    const int32_t nOldEndChar = nStartChar + (int32_t)redoData.m_oldText.size();
    if (!ReplaceText(nStartChar, nOldEndChar, redoData.m_newText, false, false)) {
        return false;
    }

    //Replacement succeeded; migrate from the Redo list to the Undo list
    m_redoList.pop_back();
    m_undoList.push_back(redoData);
    //Input after redo should start a new undo record and not merge with records before redo
    m_bLastUndoCanMerge = false;

    nEndCharIndex = nStartChar + (int32_t)redoData.m_newText.size();
    return true;
}

void RichEditData::Clear()
{
    RichTextLineInfoList lineTextInfo;
    m_lineTextInfo.swap(lineTextInfo);
    ClearDrawRichTextCache();
    //Release the capacity of line indexes and line top coordinates (return memory when the text is cleared)
    std::vector<uint32_t> lineRowBeginIndex;
    m_lineRowBeginIndex.swap(lineRowBeginIndex);
    std::vector<int32_t> lineTop;
    m_lineTop.swap(lineTop);
    m_rcTextRect.Clear();

    std::vector<int32_t> temp;
    m_rowXOffset.swap(temp);
    m_bTextRectXOffsetUpdated = false;
    m_bTextRectYOffsetUpdated = false;

    ClearUndoList();
    SetCacheDirty(false);
}

int32_t RichEditData::GetRowCount()
{
    //Check and calculate character positions
    CheckCalcTextRects();

    int32_t nRowIndex = 0; //Line number
    const size_t nLineCount = m_lineTextInfo.size();
    for (size_t nIndex = 0; nIndex < nLineCount; ++nIndex) {
        const RichTextLineInfo& lineText = *m_lineTextInfo[nIndex];
        CheckLineTextData(m_lineTextInfo, nIndex);
        nRowIndex += (int32_t)lineText.m_rowInfo.size();
    }
    return nRowIndex;
}

std::wstring RichEditData::GetRowText(int32_t nRowIndex)
{
    //Check and calculate character positions
    CheckCalcTextRects();

    std::wstring rowText;
    bool bFound = false;
    int32_t nRows = 0; //Logical line number
    const size_t nLineCount = m_lineTextInfo.size();
    for (size_t nIndex = 0; nIndex < nLineCount; ++nIndex) {
        const RichTextLineInfo& lineText = *m_lineTextInfo[nIndex];
        CheckLineTextData(m_lineTextInfo, nIndex);
        const size_t nRowCount = lineText.m_rowInfo.size();
        for (size_t nRow = 0; nRow < nRowCount; ++nRow) {
            if (nRows == nRowIndex) {
                //Locate this line
                ASSERT(!lineText.m_rowInfo[nRow].m_charInfo.Empty());
                size_t nStartIndex = 0;
                for (size_t i = 0; i < nRow; ++i) {
                    nStartIndex += lineText.m_rowInfo[i].m_charInfo.CharCount();
                }
                if (!lineText.m_rowInfo[nRow].m_charInfo.Empty()) {
                    //Note: when the text ends with a newline, an empty line is appended at the end (see AppendEmptyLine),
                    //the character layout of that empty line contains 1 character used only for caret positioning, but the line text length is 0;
                    //in this case the start index equals the line text length, which is normal, so do not assert that the start index is less than the text length
                    ASSERT((lineText.m_nLineTextLen == 0) || (nStartIndex < lineText.m_nLineTextLen));
                    std::wstring_view lineView = lineText.GetLineTextView();
                    if (nStartIndex < lineView.size()) {
                        rowText = lineView.substr(nStartIndex, lineText.m_rowInfo[nRow].m_charInfo.CharCount());
                    }
                }
                bFound = true;
                break;
            }
            ++nRows;
        }
        if (bFound) {
            break;
        }
    }
    return rowText;
}

int32_t RichEditData::RowIndex(int32_t nRowIndex)
{
    //Check and calculate character positions
    CheckCalcTextRects();

    int32_t nRowStartIndex = -1;
    bool bFound = false;
    int32_t nRows = 0; //Logical line number
    int32_t nCharCount = 0; //Total character count
    const size_t nLineCount = m_lineTextInfo.size();
    for (size_t nIndex = 0; nIndex < nLineCount; ++nIndex) {
        const RichTextLineInfo& lineText = *m_lineTextInfo[nIndex];
        CheckLineTextData(m_lineTextInfo, nIndex);
        const size_t nRowCount = lineText.m_rowInfo.size();
        for (size_t nRow = 0; nRow < nRowCount; ++nRow) {
            if (nRows == nRowIndex) {
                //Locate this line
                nRowStartIndex = nCharCount;
                bFound = true;
                break;
            }
            else {
                nCharCount += (int32_t)lineText.m_rowInfo[nRow].m_charInfo.CharCount();
            }
            ++nRows;
        }
        if (bFound) {
            break;
        }
    }
    return nRowStartIndex;
}

int32_t RichEditData::RowLength(int32_t nRowIndex)
{
    //Check and calculate character positions
    CheckCalcTextRects();

    int32_t nRowLength = 0;
    bool bFound = false;
    int32_t nRows = 0; //Logical line number
    const size_t nLineCount = m_lineTextInfo.size();
    for (size_t nIndex = 0; nIndex < nLineCount; ++nIndex) {
        const RichTextLineInfo& lineText = *m_lineTextInfo[nIndex];
        CheckLineTextData(m_lineTextInfo, nIndex);
        const size_t nRowCount = lineText.m_rowInfo.size();
        for (size_t nRow = 0; nRow < nRowCount; ++nRow) {
            if (nRows == nRowIndex) {
                //Get the character length of this line
                nRowLength = (int32_t)lineText.m_rowInfo[nRow].m_charInfo.CharCount();
                bFound = true;
                break;
            }
            ++nRows;
        }
        if (bFound) {
            break;
        }
    }
    return nRowLength;
}

int32_t RichEditData::RowFromChar(int32_t nCharIndex)
{
    if (nCharIndex < 0) {
        //Guard against negative input (the existing semantics of LineFromChar(-1) is to return line 0)
        return 0;
    }
    const int32_t nTextLength = (int32_t)GetTextLength();
    if (nTextLength < 1) {
        return 0;
    }
    //Check and calculate character positions
    CheckCalcTextRects();

    int32_t nRowIndex = 0; //Logical line number
    size_t nTextLen = 0;   //Total text length
    const size_t nLineCount = m_lineTextInfo.size();
    for (size_t nIndex = 0; nIndex < nLineCount; ++nIndex) {
        const RichTextLineInfo& lineText = *m_lineTextInfo[nIndex];
        CheckLineTextData(m_lineTextInfo, nIndex);
        nTextLen += lineText.m_nLineTextLen;
        if (nCharIndex < (int32_t)nTextLen) {
            //Locate the line
            const size_t nStartBaseLen = nTextLen - lineText.m_nLineTextLen;
            const size_t nStartLineOffset = (size_t)nCharIndex - nStartBaseLen;
            ASSERT(nStartLineOffset < lineText.m_nLineTextLen);
            //Locate within this physical line, then determine which logical line
            size_t nRowTextLen = 0;
            const size_t nRowCount = lineText.m_rowInfo.size();
            for (size_t nRow = 0; nRow < nRowCount; ++nRow) {
                const RichTextRowInfo& rowInfo = lineText.m_rowInfo[nRow];
                nRowTextLen += rowInfo.m_charInfo.CharCount();
                if (nStartLineOffset < nRowTextLen) {
                    //Locate within this logical line
                    break;
                }
                else {
                    ++nRowIndex;
                }
            }
            break;
        }
        else {
            nRowIndex += (int32_t)lineText.m_rowInfo.size();
        }
    }
    return nRowIndex;
}

void RichEditData::TruncateLimitText(std::wstring& text, int32_t nLimitLen) const
{
    if (nLimitLen <= 0) {
        return;
    }
    if ((int32_t)text.size() > nLimitLen) {
        std::wstring::value_type ch = text.at(nLimitLen);
        text.resize((size_t)nLimitLen);
        if ((ch == L'\n') && (text.back() == L'\r')) {
            text.pop_back();
        }
    }
}

bool RichEditData::FindRichText(bool bMatchCase, bool bMatchWholeWord, bool bFindDown,
                                int32_t nFindStartChar, int32_t nFindEndChar,
                                const std::wstring& findText,
                                int32_t& nFoundStartChar, int32_t& nFoundEndChar) const
{
    if (findText.empty() || (nFindStartChar == nFindEndChar) || (nFindStartChar < 0) || (nFindEndChar < 0)){
        return false;
    }
    const int32_t nTextLen = (int32_t)GetTextLength();
    if (nFindStartChar > nTextLen) {
        nFindStartChar = nTextLen;
    }
    if (nFindEndChar > nTextLen) {
        nFindEndChar = nTextLen;
    }

    int32_t nStartChar = nFindStartChar;
    int32_t nEndChar = nFindEndChar;
    if (!bFindDown) {
        nStartChar = nFindEndChar;
        nEndChar = nFindStartChar;
    }

    std::wstring text = GetTextRange(nStartChar, nEndChar);
    std::wstring findTextW = findText;
    if (!bMatchCase) {
        text = StringUtil::MakeLowerString(text);
        findTextW = StringUtil::MakeLowerString(findTextW);
    }

    size_t nPos = bFindDown ? text.find(findTextW) : text.rfind(findTextW);
    if (!bMatchWholeWord) {
        //Not a whole-word match; return immediately after one search
        bool bFound = (nPos != std::wstring::npos) ? true : false;
        if (bFound) {
            nFoundStartChar = nStartChar + (int32_t)nPos;
            nFoundEndChar = nFoundStartChar + (int32_t)findTextW.size();
        }
        return bFound;
    }

    //Whole-word match
    bool bFound = false;
    while (nPos != std::wstring::npos) {
        bFound = true;
        if (iswalnum(findTextW[0])) {
            if (nPos == 0) {
                //First character
                int32_t nStartCharIndex = nStartChar + (int32_t)nPos;
                if (nStartCharIndex > 0) {
                    std::wstring::value_type charBeforeStart = 0;
                    std::wstring temp = GetTextRange(nStartCharIndex - 1, nStartCharIndex);
                    ASSERT(temp.size() == 1);
                    if (temp.size() == 1) {
                        charBeforeStart = temp[0];
                    }
                    if (iswalnum(charBeforeStart)) {
                        bFound = false;
                    }
                }
            }
            else {
                //Not the first character
                if (iswalnum(text[nPos - 1])) {
                    bFound = false;
                }
            }
        }
        if (iswalnum(findTextW[findTextW.size() - 1])) {
            if ((nPos + findTextW.size()) >= text.size()) {
                //Last character
                int32_t nEndCharIndex = nStartChar + (int32_t)nPos + (int32_t)findTextW.size();
                if (nEndCharIndex < nTextLen) {
                    std::wstring::value_type charAfterEnd = 0;
                    std::wstring temp = GetTextRange(nEndCharIndex, nEndCharIndex + 1);
                    ASSERT(temp.size() == 1);
                    if (temp.size() == 1) {
                        charAfterEnd = temp[0];
                    }
                    if (iswalnum(charAfterEnd)) {
                        bFound = false;
                    }
                }
            }
            else {
                //Not the last character
                if (iswalnum(text[nPos + findTextW.size()])) {
                    bFound = false;
                }
            }            
        }
        if(bFound) {
            nFoundStartChar = nStartChar + (int32_t)nPos;
            nFoundEndChar = nFoundStartChar + (int32_t)findTextW.size();
            break;
        }
        else {
            //Continue searching
            if (!bFindDown && (nPos == 0)) {
                //Reached the start of the string without a match
                break;
            }
            size_t nLastPos = nPos;
            nPos = bFindDown ? text.find(findTextW, nPos + 1) : text.rfind(findTextW, nPos - 1);
            ASSERT(nLastPos != nPos);
            if (nLastPos == nPos) {
                //Avoid infinite loops
                break;
            }
        }
    }
    return bFound;
}

} //namespace ui
