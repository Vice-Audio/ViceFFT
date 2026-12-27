# Vice Audio repository policy 1.4.0

Review each change on its own branch. Use a separate worktree and make one independently testable and reversible change per commit, including its tests and related documentation. Split unrelated edits even when they touch the same file. Retain the individual commits when merging.

Write an English title such as `fix(fft): handle empty input`. Record the checks performed and their results. Before merging a contribution, a maintainer prepares the reviewed commit series, checks the full diff and confirms the local results for the current base, head and merge tree. The PR check verifies the title, the individual commits and the `vice/local-ci` receipt. Keep private logs and customer data out of public commits.

This policy governs repository changes. It preserves the licence, attribution and terms shipped with each release. A new release needs a separate review of the package and its redistribution rights.

## Vice Audio 저장소 정책 1.4.0

작업마다 별도 브랜치와 worktree를 사용합니다. 한 커밋에는 독립적으로 검사하고 되돌릴 수 있는 변경 하나와 관련 시험·문서를 담습니다. 같은 파일이라도 목적이 다르면 변경 구간을 분리합니다. 병합할 때 개별 커밋을 보존합니다.

제목은 `fix(fft): handle empty input`처럼 영어로 쓰고 실행한 검사와 결과를 기록합니다. 병합 전 담당자는 검토한 커밋을 정리하고 전체 차이와 현재 기준 커밋, 제안 커밋 및 예상 병합 트리의 로컬 검증 결과를 확인합니다. PR 검사는 제목과 개별 커밋, `vice/local-ci` 기록을 대조합니다. 내부 로그와 고객 자료는 공개 커밋에서 제외합니다.

이 정책은 저장소 변경에 적용합니다. 기존 배포본의 라이선스, 출처와 이용 조건을 보존합니다. 새 배포본은 패키지와 재배포 권리를 별도로 검토합니다.
