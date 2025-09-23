#include <iostream>
#include <vector>
#include <set>
#include <cstring>

class CDefectMapFile
{
public:
    struct DEFECT_PIXEL_INFO
    {
        int x;
        int y;

        DEFECT_PIXEL_INFO(int nX = 0, int nY = 0)
        {
            x = nX;
            y = nY;
        }
    };

    struct DEFECT_LINE_INFO
    {
        int startPos;
        int endPos;
        int linePos;
        int type; //0: horizontal, 1: vertical

        DEFECT_LINE_INFO()
        {
            memset(this, 0, sizeof(DEFECT_LINE_INFO));
        }
    };

    typedef std::vector<DEFECT_PIXEL_INFO> DEFECT_PIXEL_VECTOR;
    typedef std::vector<DEFECT_LINE_INFO> DEFECT_LINE_VECTOR;
};

class DetectionLineAlgorithm
{
private:
    // 이미지 크기
    int nWidth = 3548;
    int nHeight = 4316;

    // Detection Field 영역
    struct Field
    {
        int start;
        int end;
        Field(int s, int e) : start(s), end(e) {}
    };

    Field x1{ 643, 1288 };
    Field x2{ 1451, 2096 };
    Field x3{ 2259, 2904 };
    Field y1{ 1027, 1672 };
    Field y2{ 1835, 2480 };
    Field y3{ 2643, 3288 };

    // Detection Line 파라미터
    int nStartLine = 128;
    int nInterval = 256;
    int nOriginalStartLine = 128; // 원복용

    // Defect 정보
    CDefectMapFile::DEFECT_PIXEL_VECTOR pixelDefects;
    CDefectMapFile::DEFECT_LINE_VECTOR lineDefects;

public:
    DetectionLineAlgorithm()
    {
        // 테스트용 defect 데이터 초기화
        InitializeTestDefects();
    }

    void InitializeTestDefects()
    {
        // 테스트용 pixel defects 추가
        pixelDefects.push_back(CDefectMapFile::DEFECT_PIXEL_INFO(700, 1200));
        pixelDefects.push_back(CDefectMapFile::DEFECT_PIXEL_INFO(1500, 1900));
        pixelDefects.push_back(CDefectMapFile::DEFECT_PIXEL_INFO(2300, 2700));
        pixelDefects.push_back(CDefectMapFile::DEFECT_PIXEL_INFO(800, 1400));

        // 테스트용 line defects 추가 (horizontal lines)
        CDefectMapFile::DEFECT_LINE_INFO lineDefect1;
        lineDefect1.startPos = 600;
        lineDefect1.endPos = 1300;
        lineDefect1.linePos = 1200;
        lineDefect1.type = 0; // horizontal
        lineDefects.push_back(lineDefect1);

        CDefectMapFile::DEFECT_LINE_INFO lineDefect2;
        lineDefect2.startPos = 1400;
        lineDefect2.endPos = 2100;
        lineDefect2.linePos = 1900;
        lineDefect2.type = 0; // horizontal
        lineDefects.push_back(lineDefect2);
    }

    // Detection Line 좌표들을 생성 (기본 - 현재 nStartLine 사용)
    std::vector<int> GetDetectionLines()
    {
        return GetDetectionLines(nStartLine);
    }

    // Detection Line 좌표들을 생성 (오버로드 - 특정 startLine 사용)
    std::vector<int> GetDetectionLines(int startLine)
    {
        std::vector<int> detectionLines;

        for (int n = 0; ; n++)
        {
            int yPos = startLine + (n * nInterval);
            if (yPos >= nHeight) break;

            // 모든 Field y1, y2, y3 중 하나라도 범위 내에 있으면 detection line
            if ((yPos >= y1.start && yPos <= y1.end) ||
                (yPos >= y2.start && yPos <= y2.end) ||
                (yPos >= y3.start && yPos <= y3.end))
            {
                detectionLines.push_back(yPos);
            }
        }

        return detectionLines;
    }

    // Defect가 있는 모든 좌표를 반환
    std::set<std::pair<int, int>> GetDefectCoordinates()
    {
        std::set<std::pair<int, int>> defectCoords;

        // Pixel defects
        for (const auto& pixelDefect : pixelDefects)
        {
            defectCoords.insert({ pixelDefect.x, pixelDefect.y });
        }

        // Line defects
        for (const auto& lineDefect : lineDefects)
        {
            if (lineDefect.type == 0) // horizontal line
            {
                for (int x = lineDefect.startPos; x <= lineDefect.endPos; x++)
                {
                    defectCoords.insert({ x, lineDefect.linePos });
                }
            }
            else // vertical line
            {
                for (int y = lineDefect.startPos; y <= lineDefect.endPos; y++)
                {
                    defectCoords.insert({ lineDefect.linePos, y });
                }
            }
        }

        return defectCoords;
    }

    // 충돌하는 좌표의 개수를 반환
    int GetConflictCount()
    {
        auto detectionLines = GetDetectionLines();
        auto defectCoords = GetDefectCoordinates();
        int conflictCount = 0;

        for (int detectionY : detectionLines)
        {
            // Detection Line의 모든 x 좌표에 대해 확인
            for (int x = 0; x < nWidth; x++)
            {
                // 1) Detection Line 좌표인가?
                bool isDetectionLine = true; // y가 detection line이므로 true

                // 2) Defect 좌표인가?
                bool isDefectCoord = defectCoords.find({ x, detectionY }) != defectCoords.end();

                // 3) Detection Field 내부 좌표인가? (y는 이미 detection line 조건에서 만족됨)
                bool isInField = ((x >= x1.start && x <= x1.end) ||
                    (x >= x2.start && x <= x2.end) ||
                    (x >= x3.start && x <= x3.end));

                if (isDetectionLine && isDefectCoord && isInField)
                {
                    conflictCount++;
                }
            }
        }

        return conflictCount;
    }

    // 세 조건을 모두 만족하는 좌표가 있는지 확인 (빠른 검사)
    bool HasConflictingCoordinates()
    {
        auto detectionLines = GetDetectionLines();
        auto defectCoords = GetDefectCoordinates();

        for (int detectionY : detectionLines)
        {
            // Detection Line의 모든 x 좌표에 대해 확인
            for (int x = 0; x < nWidth; x++)
            {
                // 2) Defect 좌표인가?
                bool isDefectCoord = defectCoords.find({ x, detectionY }) != defectCoords.end();

                // 3) Detection Field 내부 좌표인가? (y는 이미 detection line 조건에서 만족됨)
                bool isInField = ((x >= x1.start && x <= x1.end) ||
                    (x >= x2.start && x <= x2.end) ||
                    (x >= x3.start && x <= x3.end));

                if (isDefectCoord && isInField)
                {
                    std::cout << "충돌 좌표 발견: (" << x << ", " << detectionY << ")" << std::endl;
                    return true; // 하나라도 발견하면 바로 반환
                }
            }
        }

        return false;
    }

    // 최적화된 분할 검색 방식으로 충돌 해결 시도
    bool TryResolveConflict()
    {
        std::cout << "\n=== 충돌 해결 시도 ===" << std::endl;

        int originalConflictCount = GetConflictCount();
        int originalDetectionLineCount = GetDetectionLines().size();

        std::cout << "현재 충돌 개수: " << originalConflictCount << std::endl;
        std::cout << "현재 Detection Line 개수: " << originalDetectionLineCount << std::endl;

        int bestStartLine = nOriginalStartLine;
        int minConflictCount = originalConflictCount;
        int totalChecks = 0;

        // 1. 양의 방향 검색 (a = 1, 2, 3, ...)
        std::cout << "\n[양의 방향 검색]" << std::endl;
        for (int a = 1; a < nInterval; a++)
        {
            int newStartLine = nOriginalStartLine + a;

            // Detection Line 개수 확인 (감소하면 중단)
            int currentDetectionLineCount = GetDetectionLines(newStartLine).size();
            if (currentDetectionLineCount < originalDetectionLineCount)
            {
                std::cout << "a=" << a << "에서 Detection Line 개수 감소(" << currentDetectionLineCount
                    << " < " << originalDetectionLineCount << "), 양의 방향 검색 중단" << std::endl;
                break;
            }

            nStartLine = newStartLine;
            int currentConflictCount = GetConflictCount();
            totalChecks++;

            std::cout << "a=+" << a << ", nStart=" << nStartLine << ", 개수=" << currentDetectionLineCount
                << ", 충돌=" << currentConflictCount << std::endl;

            if (currentConflictCount == 0)
            {
                std::cout << "충돌 해결됨! nStart = " << nStartLine << std::endl;
                std::cout << "총 " << totalChecks << "번의 검사로 해결" << std::endl;
                return true;
            }

            if (currentConflictCount < minConflictCount)
            {
                minConflictCount = currentConflictCount;
                bestStartLine = nStartLine;
            }
        }

        // 2. 음의 방향 검색 (a = -1, -2, -3, ...)
        std::cout << "\n[음의 방향 검색]" << std::endl;
        for (int a = 1; a < nInterval; a++)
        {
            int newStartLine = nOriginalStartLine - a;
            if (newStartLine < 0) break;  // 음수가 되면 중단

            // Detection Line 개수 확인 (감소하면 중단)
            int currentDetectionLineCount = GetDetectionLines(newStartLine).size();
            if (currentDetectionLineCount < originalDetectionLineCount)
            {
                std::cout << "a=-" << a << "에서 Detection Line 개수 감소(" << currentDetectionLineCount
                    << " < " << originalDetectionLineCount << "), 음의 방향 검색 중단" << std::endl;
                break;
            }

            nStartLine = newStartLine;
            int currentConflictCount = GetConflictCount();
            totalChecks++;

            std::cout << "a=-" << a << ", nStart=" << nStartLine << ", 개수=" << currentDetectionLineCount
                << ", 충돌=" << currentConflictCount << std::endl;

            if (currentConflictCount == 0)
            {
                std::cout << "충돌 해결됨! nStart = " << nStartLine << std::endl;
                std::cout << "총 " << totalChecks << "번의 검사로 해결" << std::endl;
                return true;
            }

            if (currentConflictCount < minConflictCount)
            {
                minConflictCount = currentConflictCount;
                bestStartLine = nStartLine;
            }
        }

        std::cout << "\n[검색 완료] 총 " << totalChecks << "번의 충돌 검사 수행 (기존 방식 대비 "
            << ((255 - totalChecks) * 100 / 255) << "% 성능 향상)" << std::endl;

        // 최적 값으로 설정
        if (bestStartLine != nOriginalStartLine)
        {
            nStartLine = bestStartLine;
            int finalDetectionLineCount = GetDetectionLines().size();
            std::cout << "가장 적은 충돌(" << minConflictCount << "개)을 가진 nStart = "
                << bestStartLine << "로 설정 (Detection Line 개수: " << finalDetectionLineCount << ")" << std::endl;
        }
        else
        {
            nStartLine = nOriginalStartLine;
            std::cout << "개선되지 않음. 원래 값(" << nOriginalStartLine << ")으로 유지" << std::endl;
        }

        return false;
    }

    // 현재 상태 출력
    void PrintCurrentState()
    {
        std::cout << "\n=== 현재 상태 ===" << std::endl;
        std::cout << "이미지 크기: " << nWidth << " x " << nHeight << std::endl;
        std::cout << "Detection Field:" << std::endl;
        std::cout << "  x1: (" << x1.start << ", " << x1.end << ")" << std::endl;
        std::cout << "  x2: (" << x2.start << ", " << x2.end << ")" << std::endl;
        std::cout << "  x3: (" << x3.start << ", " << x3.end << ")" << std::endl;
        std::cout << "  y1: (" << y1.start << ", " << y1.end << ")" << std::endl;
        std::cout << "  y2: (" << y2.start << ", " << y2.end << ")" << std::endl;
        std::cout << "  y3: (" << y3.start << ", " << y3.end << ")" << std::endl;
        std::cout << "nStartLine: " << nStartLine << std::endl;
        std::cout << "nInterval: " << nInterval << std::endl;

        auto detectionLines = GetDetectionLines();
        std::cout << "\nDetection Lines (y좌표): ";
        for (int i = 0; i < (int)detectionLines.size(); i++)
        {
            std::cout << detectionLines[i];
            if (i < (int)detectionLines.size() - 1) std::cout << ", ";
        }
        std::cout << " (총 " << detectionLines.size() << "개)" << std::endl;

        std::cout << "\nDefect 정보:" << std::endl;
        std::cout << "  Pixel Defects: " << pixelDefects.size() << "개" << std::endl;
        for (const auto& defect : pixelDefects)
        {
            std::cout << "    (" << defect.x << ", " << defect.y << ")" << std::endl;
        }
        std::cout << "  Line Defects: " << lineDefects.size() << "개" << std::endl;
        for (const auto& defect : lineDefects)
        {
            std::cout << "    " << (defect.type == 0 ? "Horizontal" : "Vertical")
                << " Line at " << defect.linePos
                << " from " << defect.startPos << " to " << defect.endPos << std::endl;
        }
    }

    void RunAlgorithm()
    {
        std::cout << "=== Detection Line Algorithm 테스트 ===" << std::endl;

        PrintCurrentState();

        std::cout << "\n=== 충돌 검사 ===" << std::endl;
        if (HasConflictingCoordinates())
        {
            std::cout << "충돌 발생! 해결을 시도합니다." << std::endl;
            TryResolveConflict();
        }
        else
        {
            std::cout << "충돌 없음. 현재 설정이 유효합니다." << std::endl;
        }

        std::cout << "\n=== 최종 상태 ===" << std::endl;
        PrintCurrentState();
    }

    // 테스트를 위한 setter 함수들
    void SetStartLine(int start) { nStartLine = start; nOriginalStartLine = start; }
    void SetInterval(int interval) { nInterval = interval; }
    void AddPixelDefect(int x, int y) { pixelDefects.push_back(CDefectMapFile::DEFECT_PIXEL_INFO(x, y)); }
    void AddLineDefect(int startPos, int endPos, int linePos, int type)
    {
        CDefectMapFile::DEFECT_LINE_INFO defect;
        defect.startPos = startPos;
        defect.endPos = endPos;
        defect.linePos = linePos;
        defect.type = type;
        lineDefects.push_back(defect);
    }
};

int main()
{
    DetectionLineAlgorithm algorithm;

    // 기본 테스트 실행
    algorithm.RunAlgorithm();

    std::cout << "\n\n=== 추가 테스트 케이스 ===" << std::endl;

    // Defect 구성만 변경하여 충돌 유발 테스트
    std::cout << "\n--- Defect 추가로 충돌 유발 테스트 ---" << std::endl;

    // 기존 detection line은 y 필드 범위에 포함되는 것들만 생성됨
    // y1(1027-1672): 1152, 1408, 1664
    // y2(1835-2480): 1920, 2176, 2432  
    // y3(2643-3288): 2688, 2944, 3200

    // detection line 1152와 x1 field가 겹치는 곳에 pixel defect 추가
    algorithm.AddPixelDefect(800, 1152);  // x1 범위(643-1288) 내의 점

    // detection line 2176과 x2 field가 겹치는 곳에 horizontal line defect 추가  
    algorithm.AddLineDefect(1500, 1600, 2176, 0); // x2 범위(1451-2096) 내의 수평선

    algorithm.RunAlgorithm();

    std::cout << "\n\n=== 최적화 테스트: 진짜 어려운 케이스 ===\n" << std::endl;

    // 정말로 피하기 어려운 상황 만들기: 필드 범위 내 모든 가능한 detection line에 defect 배치
    DetectionLineAlgorithm algorithmReallyHard;

    // y1 필드(1027-1672) 내에서 256 간격으로 가능한 모든 detection line을 찾고 defect 배치
    // nStart가 128~383 범위에서 변할 때, y1 내의 detection line들:
    // 1152, 1408, 1664 (기본값)
    // 1153, 1409, 1665 (nStart=129일 때)
    // ... 이런 식으로 연속됨

    std::vector<int> y1_possible_lines;
    for (int start = 128; start < 128 + 256; start++)
    {
        for (int n = 0; ; n++)
        {
            int y = start + n * 256;
            if (y > 1672) break;
            if (y >= 1027 && y <= 1672)
            {
                y1_possible_lines.push_back(y);
            }
        }
    }

    // y1 필드의 가능한 모든 detection line에 defect 배치
    for (int y : y1_possible_lines)
    {
        algorithmReallyHard.AddPixelDefect(700, y);   // x1 범위 내
        algorithmReallyHard.AddPixelDefect(1000, y);  // x1 범위 내
    }

    // y2 필드에서도 마찬가지
    std::vector<int> y2_possible_lines;
    for (int start = 128; start < 128 + 256; start++)
    {
        for (int n = 0; ; n++)
        {
            int y = start + n * 256;
            if (y > 2480) break;
            if (y >= 1835 && y <= 2480)
            {
                y2_possible_lines.push_back(y);
            }
        }
    }

    for (int y : y2_possible_lines)
    {
        algorithmReallyHard.AddPixelDefect(1600, y);  // x2 범위 내
        algorithmReallyHard.AddPixelDefect(1900, y);  // x2 범위 내
    }

    // y3 필드에서도 마찬가지
    std::vector<int> y3_possible_lines;
    for (int start = 128; start < 128 + 256; start++)
    {
        for (int n = 0; ; n++)
        {
            int y = start + n * 256;
            if (y > 3288) break;
            if (y >= 2643 && y <= 3288)
            {
                y3_possible_lines.push_back(y);
            }
        }
    }

    for (int y : y3_possible_lines)
    {
        algorithmReallyHard.AddPixelDefect(2400, y);  // x3 범위 내
        algorithmReallyHard.AddPixelDefect(2700, y);  // x3 범위 내
    }

    std::cout << "y1 가능한 detection line 개수: " << y1_possible_lines.size() << std::endl;
    std::cout << "y2 가능한 detection line 개수: " << y2_possible_lines.size() << std::endl;
    std::cout << "y3 가능한 detection line 개수: " << y3_possible_lines.size() << std::endl;
    std::cout << "필드별 모든 가능한 detection line에 defect 배치한 극한 테스트:" << std::endl;
    algorithmReallyHard.RunAlgorithm();

    return 0;
}