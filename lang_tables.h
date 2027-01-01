#pragma once
// 本文件由 build_lang_tables.py 自动生成，请勿手改（改文案请改脚本后重新运行）。
struct Lang {
    const char* langLabel; const char* overview; const char* stTotal; const char* stDone;
    const char* stTodo; const char* stDirty; const char* actions; const char* applyBtn;
    const char* scanBtn; const char* resetBtn; const char* reloadBtn; const char* scanningSuffix;
    const char* listHeader; const char* filterHint; const char* tabTodo; const char* tabDone;
    const char* tabAll; const char* badgeDirty; const char* badgeTodo; const char* badgeDone;
    const char* origPrefix; const char* inputHint; const char* rowApply; const char* rowClear;
    const char* bannerSaved; const char* bannerWriteFail; const char* rowWriteFail; const char* fmtBatchOk;
    const char* fmtBatchPartial; const char* bannerScanBusy; const char* bannerScanStart; const char* bannerScanFail;
    const char* fmtResetDone; const char* bannerReloadOk; const char* bannerReloadFail; const char* rowNotApplied;
    const char* bannerRowFail; const char* emptyDict; const char* noTodo; const char* emptyCategory;
    const char* msgActivePrefix; const char* msgDictReady; const char* errCtrl; const char* errSlash;
    const char* msgTargetNow; const char* msgNoSrcDup; const char* msgSavedOnly; const char* msgWasEn;
    const char* msgSynced; const char* msgRestored; const char* msgApplied; const char* msgDupFail;
    const char* msgNoDirty;
};
constexpr int kLangCount = 17;  // 不含 auto
constexpr int kLangComboCount = 18;  // 含 auto，共 18
static const char* const kLangCodes[kLangCount] = { "en", "zhs", "zht", "ja", "ko", "de", "fr", "it", "es", "pl", "ru", "ptbr", "pt", "hu", "tr", "uk", "ar" };
static const char* const kLangComboCodes[kLangComboCount] = { "auto", "en", "zhs", "zht", "ja", "ko", "de", "fr", "it", "es", "pl", "ru", "ptbr", "pt", "hu", "tr", "uk", "ar" };
static const char* const kLangComboNames[kLangComboCount] = { "Auto (System)", "English", "Chinese (Simplified)", "Chinese (Traditional)", "Japanese", "Korean", "German", "French", "Italian", "Spanish", "Polish", "Russian", "Portuguese (BR)", "Portuguese", "Hungarian", "Turkish", "Ukrainian", "Arabic" };
static const Lang kLangTables[kLangCount] = {
    // en
    Lang{
        "Language", "Overview", "Total: ",
        "Translated: ", "Untranslated: ", "Unapplied: ",
        "Actions", "Apply ({})", "Scan for new titles",
        "Reset all to English", "Reload from file", " (scanning in background...)",
        "Titles (press Enter or click outside to apply)", "Filter (original or translated text)", "Untranslated",
        "Translated", "All", "[Unapplied] ",
        "[TODO] ", "[OK] ", "Original: ",
        "Type translation (empty = English)", "Apply", "Clear",
        "Saved to dictionary (persists after game restart).", "WARNING: Failed to write dictionary (file may be in use). Menu changes will revert on restart!", "Write failed: this change reverts after restart!",
        "Processed {}: {} succeeded.", "Processed {}: {} succeeded, {} not applied (see row notes).", "Background scan is running, please wait...",
        "Background scan started; new titles will be added to the list automatically.", "Cannot start scan (dictionary not loaded). Fix the JSON syntax and click Reload.", "Restored {} titles to English and cleared their translations (keys kept).",
        "Reloaded dictionary and applied changes (unsaved input was reset).", "Failed to load dictionary JSON. Current list unchanged; please check JSON syntax.", "Row not applied (see note; dictionary unchanged).",
        "1 row not applied (see its note; dictionary unchanged).", "Dictionary is empty (click Scan for new titles, or add entries in the JSON).", "All caught up — no untranslated titles here!",
        "No items in this category (or hidden by filter).", "Active: ", "Saved in dictionary (original section not currently in the menu).",
        "Not applied: control characters are not allowed (dictionary unchanged).", "Not applied: '/' or '\\' is not allowed (dictionary unchanged).", "Already at target title; dictionary synced.",
        "Not applied: original not in menu and target name is already taken (dictionary unchanged).", "Saved to dictionary: original section not in menu; will apply automatically when loaded.", "Already English; dictionary synced.",
        "Title already matches; dictionary synced.", "Restored English and updated dictionary (persists after restart).", "Renamed and saved to dictionary (persists after restart).",
        "Failed: duplicate title or rejected by SMF (dictionary unchanged).", "No unsaved changes"
    },
    // zhs
    Lang{
        "界面语言", "翻译概览", "总计 ",
        "已翻译 ", "未翻译 ", "未提交 ",
        "操作", "应用修改 ({})", "扫描新标题",
        "全部恢复英文", "从文件重载词典", "（后台扫描中…）",
        "标题列表（输入回车或点出输入框即生效）", "搜索过滤（按英文原文或输入框文字）", "待翻译",
        "已翻译", "全部", "[未提交] ",
        "[待译] ", "[已译] ", "原文: ",
        "填入译文（留空恢复英文）", "应用", "清除",
        "已写入词典文件（重启游戏后依然生效）。", "警告：词典文件写盘失败（可能被外部编辑占用），磁盘文件未改动；菜单里已改的部分重启后会还原！", "注意：写词典失败，本次改动重启后会还原！",
        "本次处理 {} 项：成功 {} 项。", "本次处理 {} 项：成功 {} 项，未应用 {} 项（见对应行提示）。", "后台正在扫描中，请稍候…",
        "已开始后台扫描插件 DLL（不卡菜单），完成后新标题会自动追加到下方列表。", "当前无法启动扫描（词典未成功载入，请先修正 JSON 语法后点「从文件重载词典」）。", "已恢复 {} 项为英文原名，并同步清空词典对应译文（键名保留，方便以后重填）。",
        "已重新载入词典并应用（未提交的输入已重置）。", "词典文件读取/解析失败，未覆盖当前列表，请检查 JSON 语法。", "该行未应用，见提示（词典未改动）。",
        "有 1 项未应用，请查看该行提示（词典未改动）。", "词典暂无条目（点「扫描新标题」自动收集，或手动往 JSON 添加）。", "太好了，当前没有待翻译的标题！",
        "本分类下暂无条目（或均被过滤条件筛掉）。", "当前已生效: ", "译文已存入词典（当前菜单尚未应用或对应分区未加载）",
        "未应用：译文不能包含换行等控制字符（词典未改动）", "未应用：译文不能包含 / 或 \\（词典未改动）", "已处于目标译文状态，已同步词典",
        "未应用：原文不在菜单中，且目标译名已被其它分区占用（词典未改动）", "已写入词典：当前菜单未找到该原文分区，启用对应 mod 后将自动生效", "原本就是英文，已同步词典",
        "标题已是该译文，已同步词典", "已恢复英文并更新词典（重启保持）", "已实时改名并写入词典（重启保持）",
        "应用失败：与其他标题重名或被 SMF 拒绝（词典未改动）", "无未提交改动"
    },
    // zht
    Lang{
        "介面語言", "翻譯概覽", "總計 ",
        "已翻譯 ", "未翻譯 ", "未提交 ",
        "操作", "套用修改 ({})", "掃描新標題",
        "全部恢復英文", "從檔案重新載入", "（背景掃描中…）",
        "標題列表（按 Enter 或點擊輸入框外即生效）", "搜尋過濾（依原文或輸入框文字）", "待翻譯",
        "已翻譯", "全部", "[未套用] ",
        "[待譯] ", "[已譯] ", "原文: ",
        "填入譯文（留空恢復英文）", "套用", "清除",
        "已寫入詞典檔案（重啟遊戲後依然生效）。", "警告：詞典檔案寫入失敗（可能被外部程式佔用），磁碟檔案未變更；選單內已改的部分重啟後會還原！", "注意：寫入失敗，本次變更重啟後會還原！",
        "本次處理 {} 項：成功 {} 項。", "本次處理 {} 項：成功 {} 項，未套用 {} 項（見對應行提示）。", "正在背景掃描中，請稍候…",
        "已開始背景掃描插件 DLL（不影響選單流暢度），完成後新標題會自動加入下方列表。", "目前無法開始掃描（詞典未載入）。請先修正 JSON 語法再按「重新載入詞典」。", "已將 {} 項恢復為英文原名，並同步清空詞典對應譯文（保留鍵名以便日後重填）。",
        "已重新載入詞典並套用（未提交的輸入已重設）。", "詞典檔案讀取/解析失敗，未覆寫目前列表，請檢查 JSON 語法。", "此行未套用，請見提示（詞典未變更）。",
        "有 1 項未套用，請查看該行提示（詞典未變更）。", "詞典目前沒有項目（按「掃描新標題」自動收集，或手動加入 JSON）。", "太好了，目前沒有待翻譯的標題！",
        "此分類下沒有項目（或均被過濾條件隱藏）。", "目前已生效: ", "譯文已存入詞典（目前選單尚未套用或對應分區未載入）",
        "未套用：譯文不可包含換行等控制字元（詞典未變更）", "未套用：譯文不可包含 / 或 \\（詞典未變更）", "已是目標譯名，已同步詞典",
        "未套用：找不到原文，且譯名已被其他分區佔用（詞典未變更）", "已寫入詞典：目前選單找不到該原文分區，載入對應 mod 後將自動生效", "本來就是英文，已同步詞典",
        "標題已是該譯文，已同步詞典", "已恢復英文並更新詞典（重啟後維持）", "已即時改名並寫入詞典（重啟後維持）",
        "套用失敗：與其他標題重名或被 SMF 拒絕（詞典未變更）", "沒有未提交的修改"
    },
    // ja
    Lang{
        "言語", "概要", "合計 ",
        "翻訳済 ", "未翻訳 ", "未適用 ",
        "操作", "適用 ({})", "新しいタイトルをスキャン",
        "すべて英語に戻す", "ファイルから再読込", "（スキャン中…）",
        "タイトル一覧（Enter またはフォーカス外で確定）", "絞り込み（原文または訳文で検索）", "未翻訳",
        "翻訳済", "すべて", "[未適用] ",
        "[未訳] ", "[済] ", "原文: ",
        "訳文を入力（空欄で英語に戻す）", "適用", "クリア",
        "辞書ファイルに保存しました（ゲーム再起動後も保持）。", "警告：辞書の書き込みに失敗しました（外部編集中の可能性）。再起動すると戻ります！", "保存失敗：再起動すると元に戻ります！",
        "{} 件処理：{} 件成功。", "{} 件処理：{} 件成功、{} 件未適用（各行の注記を参照）。", "バックグラウンドでスキャン中です。しばらくお待ちください…",
        "スキャンを開始しました。見つかったタイトルは自動で下の一覧に追加されます。", "スキャンを開始できません（辞書が未読込）。JSON を修正して再読込を押してください。", "{} 件のタイトルを英語に戻し、辞書の対応訳文を消去しました（キーは残存）。",
        "辞書を再読込して適用しました（未保存の入力はリセットされました）。", "辞書 JSON の読込/解析に失敗しました。リストは変更されていません。", "未適用（注記を参照・辞書は未変更）。",
        "1 件未適用（行の注記を参照・辞書は未変更）。", "辞書に項目がありません（スキャンで自動収集するか、JSON に追加してください）。", "未翻訳のタイトルはありません！",
        "この分類に項目はありません（または絞り込みで非表示）。", "現在の状態: ", "訳文は辞書に保存済み（該当パネルは現在メニューにありません）",
        "未適用：制御文字は使えません（辞書未変更）", "未適用：/ または \\ は使えません（辞書未変更）", "すでに目的の表記です。辞書を同期しました",
        "未適用：原文がメニューにない、または訳名が重複しています（辞書未変更）", "辞書に保存しました：現在メニューに原文がありません。mod 読込後に自動適用されます", "すでに英語です。辞書を同期しました",
        "タイトルは一致済みです。辞書を同期しました", "英語に戻し、辞書を更新しました（再起動後も保持）", "名称を変更し辞書に保存しました（再起動後も保持）",
        "失敗：タイトル重複または SMF に拒否されました（辞書未変更）", "未保存の変更はありません"
    },
    // ko
    Lang{
        "언어", "개요", "전체 ",
        "번역됨 ", "미번역 ", "미적용 ",
        "작업", "적용 ({})", "새 제목 스캔",
        "모두 영어로 복원", "파일에서 다시 불러오기", " (스캔 중…)",
        "제목 목록 (Enter 또는 입력창 밖 클릭 시 적용)", "필터 (원문 또는 번역문 검색)", "미번역",
        "번역됨", "전체", "[미적용] ",
        "[미번역] ", "[완료] ", "원문: ",
        "번역 입력 (비우면 영어로 복원)", "적용", "지우기",
        "사전 파일에 저장됨 (게임 재시작 후에도 유지).", "경고: 사전 저장 실패(외부 편집 중일 수 있음). 재시작하면 메뉴 변경이 되돌아갑니다!", "저장 실패: 재시작하면 변경이 되돌아갑니다!",
        "{}건 처리: {}건 성공.", "{}건 처리: {}건 성공, {}건 미적용(각 항목 메모 확인).", "백그라운드 스캔 중입니다. 잠시만 기다려 주세요…",
        "백그라운드 스캔 시작됨. 새 제목은 자동으로 아래 목록에 추가됩니다.", "스캔을 시작할 수 없음(사전 미로드). JSON 문법을 고친 뒤 다시 불러오기를 누르세요.", "{}개 제목을 영어로 복원하고 사전의 번역값을 비웠습니다(키는 유지).",
        "사전을 다시 불러와 적용했습니다(저장 안 된 입력은 초기화됨).", "사전 JSON 읽기/분석 실패. 현재 목록은 변경되지 않았습니다.", "항목 미적용(메모 확인, 사전 미변경).",
        "1개 항목 미적용(해당 메모 확인, 사전 미변경).", "사전이 비어 있습니다(스캔으로 자동 수집하거나 JSON에 추가).", "미번역된 제목이 없습니다!",
        "이 분류에 항목이 없습니다(또는 필터에 걸림).", "현재 적용됨: ", "번역이 사전에 저장됨(현재 메뉴에 해당 구역이 없음)",
        "미적용: 제어 문자는 사용할 수 없음(사전 미변경)", "미적용: / 또는 \\ 는 사용할 수 없음(사전 미변경)", "이미 대상 표기와 같음, 사전 동기화됨",
        "미적용: 원문이 없거나 번역 이름이 이미 사용 중(사전 미변경)", "사전에 저장됨: 현재 메뉴에 원문이 없음. 모드 로드 후 자동 적용", "이미 영어임, 사전 동기화됨",
        "제목이 일치함, 사전 동기화됨", "영어로 복원하고 사전 업데이트함(재시작 후에도 유지)", "이름 변경 및 사전 저장 완료(재시작 후에도 유지)",
        "실패: 제목 중복 또는 SMF 거부(사전 미변경)", "저장 안 된 변경 없음"
    },
    // de
    Lang{
        "Sprache", "Übersicht", "Gesamt: ",
        "Übersetzt: ", "Unübersetzt: ", "Offen: ",
        "Aktionen", "Anwenden ({})", "Neue Titel scannen",
        "Alle auf Englisch", "Aus Datei neu laden", " (Scan läuft…)",
        "Titel (Enter oder außerhalb klicken zum Übernehmen)", "Filter (Original oder Übersetzung)", "Unübersetzt",
        "Übersetzt", "Alle", "[Offen] ",
        "[Offen] ", "[OK] ", "Original: ",
        "Übersetzung eingeben (leer = Englisch)", "OK", "Leeren",
        "In Wörterbuch gespeichert (bleibt nach Neustart erhalten).", "Warnung: Wörterbuch konnte nicht geschrieben werden (evtl. in Benutzung). Änderungen gehen nach Neustart verloren!", "Schreibfehler: Änderung geht nach Neustart verloren!",
        "{} bearbeitet: {} erfolgreich.", "{} bearbeitet: {} erfolgreich, {} nicht übernommen (siehe Hinweise).", "Hintergrundscan läuft, bitte warten…",
        "Hintergrundscan gestartet; neue Titel werden automatisch zur Liste hinzugefügt.", "Scan nicht möglich (Wörterbuch nicht geladen). JSON prüfen und Neu laden klicken.", "{} Titel auf Englisch zurückgesetzt und Übersetzungen geleert (Schlüssel bleiben).",
        "Wörterbuch neu geladen und angewendet (ungespeicherte Eingaben verworfen).", "Wörterbuch-JSON fehlerhaft. Liste unverändert; bitte JSON-Syntax prüfen.", "Zeile nicht übernommen (siehe Hinweis).",
        "1 Zeile nicht übernommen (siehe Hinweis).", "Wörterbuch leer (Scan starten oder Einträge in JSON ergänzen).", "Keine unübersetzten Titel mehr!",
        "Keine Einträge in dieser Kategorie (oder durch Filter ausgeblendet).", "Aktiv: ", "In Wörterbuch gespeichert (Abschnitt aktuell nicht im Menü).",
        "Nicht übernommen: Steuerzeichen nicht erlaubt (Wörterbuch unverändert).", "Nicht übernommen: / oder \\ nicht erlaubt (Wörterbuch unverändert).", "Bereits Zielname; Wörterbuch synchronisiert.",
        "Nicht übernommen: Original fehlt und Zielname ist belegt (Wörterbuch unverändert).", "In Wörterbuch gespeichert: Original nicht im Menü; wird nach Laden des Mods übernommen.", "Bereits Englisch; synchronisiert.",
        "Titel bereits identisch; synchronisiert.", "Auf Englisch zurückgesetzt und gespeichert (bleibt nach Neustart).", "Umbenannt und gespeichert (bleibt nach Neustart).",
        "Fehler: Titel doppelt oder von SMF abgelehnt (Wörterbuch unverändert).", "Keine ungespeicherten Änderungen"
    },
    // fr
    Lang{
        "Langue", "Aperçu", "Total : ",
        "Traduits : ", "Non traduits : ", "En attente : ",
        "Actions", "Appliquer ({})", "Analyser nouveaux titres",
        "Tout rétablir en anglais", "Recharger fichier", " (analyse en cours…)",
        "Titres (Entrée ou clic extérieur pour valider)", "Filtrer (original ou traduction)", "Non traduits",
        "Traduits", "Tous", "[En attente] ",
        "[À traduire] ", "[OK] ", "Original : ",
        "Saisir traduction (vide = anglais)", "OK", "Effacer",
        "Enregistré dans le dictionnaire (conservé après redémarrage).", "Attention : écriture du dictionnaire échouée (fichier peut-être ouvert). Retour en arrière au redémarrage !", "Échec d’écriture : retour à l’ancienne valeur au redémarrage !",
        "{} traité(s) : {} réussi(s).", "{} traité(s) : {} réussi(s), {} non appliqué(s) (voir notes).", "Analyse en arrière-plan en cours, patientez…",
        "Analyse lancée ; les nouveaux titres seront ajoutés automatiquement à la liste.", "Impossible de lancer l’analyse (dictionnaire non chargé). Corrigez le JSON puis rechargez.", "{} titres rétablis en anglais et traductions effacées (clés conservées).",
        "Dictionnaire rechargé et appliqué (saisies non enregistrées réinitialisées).", "Échec lecture/analyse du JSON du dictionnaire. Liste inchangée.", "Ligne non appliquée (voir note ; dictionnaire inchangé).",
        "1 ligne non appliquée (voir note ; dictionnaire inchangé).", "Dictionnaire vide (lancez Analyser ou ajoutez dans le JSON).", "Aucun titre non traduit !",
        "Aucun élément dans cette catégorie (ou masqué par le filtre).", "Actif : ", "Enregistré dans le dictionnaire (section absente du menu actuellement).",
        "Non appliqué : caractères de contrôle interdits (dictionnaire inchangé).", "Non appliqué : / ou \\ interdit (dictionnaire inchangé).", "Déjà au bon titre ; dictionnaire synchronisé.",
        "Non appliqué : original absent ou nom cible déjà pris (dictionnaire inchangé).", "Enregistré : original absent du menu ; s’appliquera au chargement du mod.", "Déjà en anglais ; synchronisé.",
        "Titre déjà conforme ; synchronisé.", "Rétabli en anglais et dictionnaire mis à jour (persistant).", "Renommé et enregistré dans le dictionnaire (persistant).",
        "Échec : titre en double ou refusé par SMF (dictionnaire inchangé).", "Aucune modification non enregistrée"
    },
    // it
    Lang{
        "Lingua", "Panoramica", "Totale: ",
        "Tradotti: ", "Da tradurre: ", "Non applicati: ",
        "Azioni", "Applica ({})", "Cerca nuovi titoli",
        "Ripristina tutto in inglese", "Ricarica da file", " (scansione in corso…)",
        "Titoli (Invio o clic fuori per applicare)", "Filtro (originale o tradotto)", "Da tradurre",
        "Tradotti", "Tutti", "[Non app.] ",
        "[Da trad.] ", "[OK] ", "Originale: ",
        "Inserisci traduzione (vuoto = inglese)", "Applica", "Svuota",
        "Salvato nel dizionario (resta dopo il riavvio).", "Attenzione: salvataggio del dizionario non riuscito (file in uso?). Le modifiche torneranno al riavvio!", "Errore di scrittura: ritorno al valore precedente al riavvio!",
        "{} elaborati: {} riusciti.", "{} elaborati: {} riusciti, {} non applicati (vedi note).", "Scansione in background in corso, attendere…",
        "Scansione avviata; i nuovi titoli verranno aggiunti automaticamente alla lista.", "Impossibile avviare la scansione (dizionario non caricato). Correggi il JSON e ricarica.", "{} titoli riportati in inglese e traduzioni azzerate (chiavi mantenute).",
        "Dizionario ricaricato e applicato (input non salvati azzerati).", "Errore nel JSON del dizionario. Elenco invariato; controlla la sintassi.", "Riga non applicata (vedi nota).",
        "1 riga non applicata (vedi nota).", "Dizionario vuoto (usa Cerca nuovi titoli o aggiungi nel JSON).", "Nessun titolo da tradurre!",
        "Nessun elemento in questa categoria (o nascosto dal filtro).", "Attivo: ", "Salvato nel dizionario (sezione non presente nel menu).",
        "Non applicato: caratteri di controllo non consentiti (dizionario invariato).", "Non applicato: / o \\ non consentiti (dizionario invariato).", "Già al titolo desiderato; dizionario sincronizzato.",
        "Non applicato: originale assente o nome già in uso (dizionario invariato).", "Salvato: originale non in menu; si applicherà al caricamento del mod.", "Già in inglese; sincronizzato.",
        "Titolo già corrispondente; sincronizzato.", "Ripristinato in inglese e dizionario aggiornato (persistente).", "Rinominato e salvato nel dizionario (persistente).",
        "Errore: titolo duplicato o rifiutato da SMF (dizionario invariato).", "Nessuna modifica non salvata"
    },
    // es
    Lang{
        "Idioma", "Resumen", "Total: ",
        "Traducidos: ", "Pendientes: ", "Sin aplicar: ",
        "Acciones", "Aplicar ({})", "Buscar nuevos títulos",
        "Restablecer todo a inglés", "Recargar archivo", " (escaneando…)",
        "Títulos (Enter o clic fuera para aplicar)", "Filtro (original o traducción)", "Pendientes",
        "Traducidos", "Todos", "[Sin aplicar] ",
        "[Pendiente] ", "[OK] ", "Original: ",
        "Escribe traducción (vacío = inglés)", "Aplicar", "Limpiar",
        "Guardado en el diccionario (se mantiene tras reiniciar).", "Aviso: no se pudo escribir el diccionario (¿archivo en uso?). Los cambios se revertirán al reiniciar.", "Error al guardar: vuelve al valor anterior al reiniciar.",
        "{} procesados: {} correctos.", "{} procesados: {} correctos, {} sin aplicar (ver notas).", "Escaneo en segundo plano en curso, espera…",
        "Escaneo iniciado; los títulos nuevos se añadirán automáticamente.", "No se puede escanear (diccionario no cargado). Corrige el JSON y recarga.", "{} títulos restaurados a inglés y traducciones borradas (claves conservadas).",
        "Diccionario recargado y aplicado (entradas sin guardar restablecidas).", "Error al leer/analizar el JSON. Lista sin cambios; revisa la sintaxis.", "Fila no aplicada (ver nota; diccionario sin cambios).",
        "1 fila no aplicada (ver nota; diccionario sin cambios).", "Diccionario vacío (usa Buscar nuevos títulos o añade en el JSON).", "¡No hay títulos pendientes!",
        "No hay elementos en esta categoría (o ocultos por el filtro).", "Activo: ", "Guardado en diccionario (sección ausente en el menú ahora).",
        "No aplicado: caracteres de control no permitidos (diccionario sin cambios).", "No aplicado: / o \\ no permitidos (diccionario sin cambios).", "Ya tiene el título deseado; diccionario sincronizado.",
        "No aplicado: original ausente o nombre ocupado (diccionario sin cambios).", "Guardado en diccionario: original ausente; se aplicará al cargar el mod.", "Ya en inglés; sincronizado.",
        "Título ya correcto; sincronizado.", "Restaurado a inglés y actualizado en diccionario (persistente).", "Renombrado y guardado en diccionario (persistente).",
        "Fallo: título duplicado o rechazado por SMF (diccionario sin cambios).", "Sin cambios sin guardar"
    },
    // pl
    Lang{
        "Język", "Przegląd", "Razem: ",
        "Przetłum.: ", "Nieprzetłum.: ", "Niezapisane: ",
        "Akcje", "Zastosuj ({})", "Skanuj nowe tytuły",
        "Przywróć angielskie", "Wczytaj z pliku", " (skanowanie…)",
        "Tytuły (Enter lub klik poza polem zapisuje)", "Filtr (oryginał lub tłumaczenie)", "Do tłum.",
        "Przetłumaczone", "Wszystkie", "[Niezapis.] ",
        "[Do tłum.]", "[OK] ", "Oryginał: ",
        "Wpisz tłumaczenie (puste = ang.)", "OK", "Wyczyść",
        "Zapisano w słowniku (zostaje po restarcie gry).", "Uwaga: zapis słownika nie powiódł się (plik zajęty?). Zmiany cofną się po restarcie!", "Błąd zapisu: po restarcie zmiana zniknie!",
        "Przetworzono {}: {} poprawnie.", "Przetworzono {}: {} poprawnie, {} niezastosowanych (zob. uwagi).", "Skanowanie w tle trwa, proszę czekać…",
        "Rozpoczęto skanowanie w tle; nowe tytuły zostaną dodane automatycznie.", "Nie można rozpocząć skanowania (słownik niewczytany). Popraw JSON i kliknij Wczytaj.", "Przywrócono {} tytułów do angielskiego i wyczyszczono tłumaczenia (klucze zostają).",
        "Wczytano ponownie słownik i zastosowano (niezapisane wpisy zresetowano).", "Błąd odczytu/analizy JSON słownika. Lista bez zmian; sprawdź składnię.", "Wiersz niezastosowany (zob. uwagę).",
        "1 wiersz niezastosowany (zob. uwagę).", "Słownik pusty (uruchom Skanuj lub dodaj wpisy w JSON).", "Brak nieprzetłumaczonych tytułów!",
        "Brak elementów w tej kategorii (lub ukryte przez filtr).", "Aktywny: ", "Zapisano w słowniku (sekcji obecnie nie ma w menu).",
        "Niezastosowano: znaki sterujące niedozwolone (słownik bez zmian).", "Niezastosowano: / lub \\ niedozwolone (słownik bez zmian).", "Już docelowy tytuł; zsynchronizowano słownik.",
        "Niezastosowano: brak oryginału lub zajęty tytuł (słownik bez zmian).", "Zapisano: brak oryginału w menu; zadziała po wczytaniu moda.", "Już po angielsku; zsynchronizowano.",
        "Tytuł zgodny; zsynchronizowano.", "Przywrócono angielski i zaktualizowano słownik (trwałe).", "Zmieniono nazwę i zapisano w słowniku (trwałe).",
        "Błąd: duplikat tytułu lub odmowa SMF (słownik bez zmian).", "Brak niezapisanych zmian"
    },
    // ru
    Lang{
        "Язык", "Обзор", "Всего: ",
        "Переведено: ", "Не переведено: ", "Не применено: ",
        "Действия", "Применить ({})", "Сканировать новые",
        "Вернуть все на англ.", "Перезагрузить файл", " (сканирование…)",
        "Названия (Enter или клик вне поля — применить)", "Фильтр (оригинал или перевод)", "Не переведены",
        "Переведены", "Все", "[Не прим.] ",
        "[Перевести] ", "[Готово] ", "Оригинал: ",
        "Введите перевод (пусто = англ.)", "OK", "Очистить",
        "Сохранено в словарь (сохранится после перезапуска).", "Внимание: не удалось записать словарь (файл занят?). После перезапуска изменения отменятся!", "Ошибка записи: после перезапуска изменение сбросится!",
        "Обработано {}: {} успешно.", "Обработано {}: {} успешно, {} не применено (см. заметки).", "Фоновое сканирование идёт, подождите…",
        "Сканирование запущено; новые названия автоматически попадут в список.", "Нельзя начать сканирование (словарь не загружен). Исправьте JSON и нажмите Перезагрузить.", "{} названий возвращены на английский, переводы очищены (ключи сохранены).",
        "Словарь перезагружен и применён (несохранённый ввод сброшен).", "Ошибка чтения/разбора JSON словаря. Список не изменён; проверьте синтаксис.", "Строка не применена (см. заметку).",
        "1 строка не применена (см. заметку).", "Словарь пуст (нажмите Сканировать новые или добавьте в JSON).", "Не переведённых названий нет!",
        "В этой категории нет элементов (или скрыто фильтром).", "Активно: ", "Сохранено в словаре (раздел сейчас отсутствует в меню).",
        "Не применено: управляющие символы запрещены (словарь не изменён).", "Не применено: / или \\ запрещены (словарь не изменён).", "Уже целевое название; словарь синхронизирован.",
        "Не применено: оригинал отсутствует или имя занято (словарь не изменён).", "Сохранено в словарь: оригинала нет в меню; применится при загрузке мода.", "Уже на английском; синхронизировано.",
        "Название уже совпадает; синхронизировано.", "Возвращено на английский и сохранено в словаре (навсегда).", "Переименовано и сохранено в словаре (навсегда).",
        "Ошибка: дубликат названия или отказ SMF (словарь не изменён).", "Нет несохранённых изменений"
    },
    // ptbr
    Lang{
        "Idioma", "Visão geral", "Total: ",
        "Traduzidos: ", "Pendentes: ", "Não aplicados: ",
        "Ações", "Aplicar ({})", "Escanear novos títulos",
        "Restaurar tudo p/ inglês", "Recarregar arquivo", " (escaneando…)",
        "Títulos (Enter ou clicar fora para aplicar)", "Filtro (original ou tradução)", "Pendentes",
        "Traduzidos", "Todos", "[Pendente] ",
        "[A traduzir] ", "[OK] ", "Original: ",
        "Digite tradução (vazio = inglês)", "Aplicar", "Limpar",
        "Salvo no dicionário (mantém após reiniciar o jogo).", "Aviso: falha ao gravar dicionário (arquivo em uso?). Mudanças revertem ao reiniciar!", "Falha na gravação: reverte ao reiniciar!",
        "{} processados: {} ok.", "{} processados: {} ok, {} não aplicados (ver notas).", "Varredura em segundo plano, aguarde…",
        "Varredura iniciada; novos títulos serão adicionados automaticamente à lista.", "Não foi possível escanear (dicionário não carregado). Corrija o JSON e recarregue.", "{} títulos restaurados para inglês e traduções limpas (chaves mantidas).",
        "Dicionário recarregado e aplicado (entradas não salvas foram limpas).", "Erro ao ler/analisar JSON do dicionário. Lista inalterada; verifique a sintaxe.", "Linha não aplicada (ver nota).",
        "1 linha não aplicada (ver nota).", "Dicionário vazio (clique Escanear novos títulos ou adicione no JSON).", "Sem títulos pendentes!",
        "Sem itens nesta categoria (ou ocultos pelo filtro).", "Ativo: ", "Salvo no dicionário (seção não está no menu no momento).",
        "Não aplicado: caracteres de controle não permitidos (dicionário inalterado).", "Não aplicado: / ou \\ não permitidos (dicionário inalterado).", "Já está no título desejado; dicionário sincronizado.",
        "Não aplicado: original ausente ou nome já em uso (dicionário inalterado).", "Salvo: original ausente do menu; aplicará ao carregar o mod.", "Já em inglês; sincronizado.",
        "Título já confere; sincronizado.", "Restaurado para inglês e dicionário atualizado (persistente).", "Renomeado e salvo no dicionário (persistente).",
        "Falha: título duplicado ou recusado pelo SMF (dicionário inalterado).", "Sem alterações não salvas"
    },
    // pt
    Lang{
        "Idioma", "Visão geral", "Total: ",
        "Traduzidos: ", "Pendentes: ", "Não aplicados: ",
        "Ações", "Aplicar ({})", "Escanear novos títulos",
        "Repor tudo p/ inglês", "Recarregar arquivo", " (escaneando…)",
        "Títulos (Enter ou clicar fora para aplicar)", "Filtro (original ou tradução)", "Pendentes",
        "Traduzidos", "Todos", "[Pendente] ",
        "[A traduzir] ", "[OK] ", "Original: ",
        "Digite tradução (vazio = inglês)", "Aplicar", "Limpar",
        "Salvo no dicionário (mantém após reiniciar o jogo).", "Aviso: falha ao gravar dicionário (arquivo em uso?). Mudanças revertem ao reiniciar!", "Falha na gravação: reverte ao reiniciar!",
        "{} processados: {} ok.", "{} processados: {} ok, {} não aplicados (ver notas).", "Varredura em segundo plano, aguarde…",
        "Varredura iniciada; novos títulos serão adicionados automaticamente à lista.", "Não foi possível escanear (dicionário não carregado). Corrija o JSON e recarregue.", "{} títulos restaurados para inglês e traduções limpas (chaves mantidas).",
        "Dicionário recarregado e aplicado (entradas não salvas foram limpas).", "Erro ao ler/analisar JSON do dicionário. Lista inalterada; verifique a sintaxe.", "Linha não aplicada (ver nota).",
        "1 linha não aplicada (ver nota).", "Dicionário vazio (clique Escanear novos títulos ou adicione no JSON).", "Sem títulos pendentes!",
        "Sem itens nesta categoria (ou ocultos pelo filtro).", "Ativo: ", "Salvo no dicionário (seção não está no menu no momento).",
        "Não aplicado: caracteres de controle não permitidos (dicionário inalterado).", "Não aplicado: / ou \\ não permitidos (dicionário inalterado).", "Já está no título desejado; dicionário sincronizado.",
        "Não aplicado: original ausente ou nome já em uso (dicionário inalterado).", "Salvo: original ausente do menu; aplicará ao carregar o mod.", "Já em inglês; sincronizado.",
        "Título já confere; sincronizado.", "Restaurado para inglês e dicionário atualizado (persistente).", "Renomeado e salvo no dicionário (persistente).",
        "Falha: título duplicado ou recusado pelo SMF (dicionário inalterado).", "Sem alterações não salvas"
    },
    // hu
    Lang{
        "Nyelv", "Áttekintés", "Összes: ",
        "Lefordítva: ", "Nincs fordítva: ", "Nem alkalmazva: ",
        "Műveletek", "Alkalmaz ({})", "Új címek keresése",
        "Összes angolra vissza", "Újratöltés fájlból", " (keresés folyamatban…)",
        "Címek (Enter vagy kívül kattintás az alkalmazáshoz)", "Szűrő (eredeti vagy fordított szöveg)", "Fordítandó",
        "Lefordítva", "Összes", "[Alk. nincs] ",
        "[Fordítandó] ", "[OK] ", "Eredeti: ",
        "Fordítás megadása (üres = angol)", "Alkalmaz", "Törlés",
        "Elmentve a szótárba (újraindítás után is megmarad).", "Figyelem: a szótár írása sikertelen (fájl használatban?). Az átnevezések újraindításkor visszaállnak!", "Írási hiba: újraindítás után visszaáll!",
        "{} feldolgozva: {} sikeres.", "{} feldolgozva: {} sikeres, {} sikertelen (lásd megjegyzések).", "Háttérben fut a keresés, kérem várjon…",
        "Háttérkeresés elindítva; az új címek automatikusan hozzáadódnak a listához.", "A keresés nem indítható (szótár nincs betöltve). Javítsa a JSON-t, majd kattintson az Újratöltésre.", "{} cím visszaállítva angolra, a fordítások törölve (a kulcsok megmaradtak).",
        "Szótár újratöltve és alkalmazva (a nem mentett bevitel eldobva).", "A szótár JSON-beolvasása/elemzése sikertelen. A lista változatlan.", "Sor nem alkalmazva (lásd megjegyzés).",
        "1 sor nem alkalmazva (lásd megjegyzés).", "A szótár üres (kattintson a Keresésre, vagy adjon hozzá JSON-bejegyzést).", "Nincs lefordítatlan cím!",
        "Nincs elem ebben a kategóriában (vagy a szűrő elrejti).", "Aktív: ", "Elmentve a szótárba (a szakasz jelenleg nincs a menüben).",
        "Nem alkalmazva: vezérlőkarakter nem engedélyezett (szótár változatlan).", "Nem alkalmazva: / vagy \\ nem engedélyezett (szótár változatlan).", "Már a kívánt cím; szótár szinkronizálva.",
        "Nem alkalmazva: eredeti hiányzik vagy a név foglalt (szótár változatlan).", "Elmentve: az eredeti nincs a menüben; mod betöltésekor automatikusan érvényesül.", "Már angolul van; szinkronizálva.",
        "A cím már megfelel; szinkronizálva.", "Visszaállítva angolra és szótár frissítve (tartós).", "Átnevezve és elmentve a szótárba (tartós).",
        "Hiba: dupla cím vagy az SMF elutasította (szótár változatlan).", "Nincs mentetlen módosítás"
    },
    // tr
    Lang{
        "Dil", "Özet", "Toplam: ",
        "Çevrildi: ", "Çevrilmedi: ", "Uygulanmadı: ",
        "İşlemler", "Uygula ({})", "Yeni başlıkları tara",
        "Tümünü İngilizceye döndür", "Dosyadan yeniden yükle", " (taranıyor…)",
        "Başlıklar (Uygulamak için Enter veya dışarı tıklayın)", "Filtre (orijinal veya çeviri)", "Çevrilmemiş",
        "Çevrilmiş", "Tümü", "[Bekliyor] ",
        "[Çevrilmedi] ", "[Tamam] ", "Orijinal: ",
        "Çeviri girin (boş = İngilizce)", "Uygula", "Temizle",
        "Sözlüğe kaydedildi (yeniden başlatınca da kalır).", "Uyarı: Sözlük yazılamadı (dosya kullanımda olabilir). Değişiklikler yeniden başlatınca geri alınır!", "Yazma hatası: yeniden başlatınca eski haline döner!",
        "{} işlendi: {} başarılı.", "{} işlendi: {} başarılı, {} uygulanmadı (notlara bakın).", "Arka planda tarama yapılıyor, lütfen bekleyin…",
        "Arka plan taraması başladı; yeni başlıklar listeye otomatik eklenecek.", "Tarama başlatılamıyor (sözlük yüklü değil). JSON’u düzeltip Yeniden yükle’ye tıklayın.", "{} başlık İngilizceye döndürüldü, çevirileri temizlendi (anahtarlar korundu).",
        "Sözlük yeniden yüklendi ve uygulandı (kaydedilmemiş girişler sıfırlandı).", "Sözlük JSON okuma/çözümleme hatası. Liste değişmedi; sözdizimini kontrol edin.", "Satır uygulanmadı (nota bakın).",
        "1 satır uygulanmadı (nota bakın).", "Sözlük boş (Yeni başlıkları tara’ya tıklayın veya JSON’a ekleyin).", "Çevrilmemiş başlık yok!",
        "Bu kategoride öğe yok (veya filtre gizliyor).", "Aktif: ", "Sözlüğe kaydedildi (bölüm şu an menüde yok).",
        "Uygulanmadı: kontrol karakterleri yasak (sözlük değişmedi).", "Uygulanmadı: / veya \\ yasak (sözlük değişmedi).", "Zaten hedef başlıkta; sözlük eşitlendi.",
        "Uygulanmadı: orijinal yok veya isim kullanımda (sözlük değişmedi).", "Sözlüğe kaydedildi: orijinal menüde yok; mod yüklendiğinde uygulanır.", "Zaten İngilizce; eşitlendi.",
        "Başlık zaten aynı; eşitlendi.", "İngilizceye döndürüldü ve sözlük güncellendi (kalıcı).", "Yeniden adlandırıldı ve sözlüğe kaydedildi (kalıcı).",
        "Hata: başlık kopya veya SMF reddetti (sözlük değişmedi).", "Kaydedilmemiş değişiklik yok"
    },
    // uk
    Lang{
        "Мова", "Огляд", "Усього: ",
        "Перекладено: ", "Не перекладено: ", "Не застосовано: ",
        "Дії", "Застосувати ({})", "Сканувати нові",
        "Повернути все англійською", "Перезавантажити з файлу", " (сканування…)",
        "Назви (Enter або клік поза полем — застосувати)", "Фільтр (оригінал або переклад)", "Не перекладені",
        "Перекладені", "Усі", "[Не заст.] ",
        "[Перекласти] ", "[Готово] ", "Оригінал: ",
        "Введіть переклад (порожньо = англ.)", "OK", "Очистити",
        "Збережено у словнику (зберігається після перезапуску).", "Увага: не вдалося записати словник (файл зайнятий?). Зміни скасуються після перезапуску!", "Помилка запису: після перезапуску зміна зникне!",
        "Опрацьовано {}: {} успішно.", "Опрацьовано {}: {} успішно, {} не застосовано (див. нотатки).", "Триває фонове сканування, зачекайте…",
        "Фонове сканування розпочато; нові назви буде автоматично додано до списку.", "Не можна розпочати сканування (словник не завантажено). Виправте JSON і натисніть Перезавантажити.", "{} назв повернуто англійською, переклади очищено (ключі збережено).",
        "Словник перезавантажено й застосовано (незбережене введення скинуто).", "Помилка читання/розбору JSON словника. Список не змінено; перевірте синтаксис.", "Рядок не застосовано (див. нотатку).",
        "1 рядок не застосовано (див. нотатку).", "Словник порожній (натисніть Сканувати нові або додайте у JSON).", "Неперекладених назв немає!",
        "У цій категорії немає елементів (або приховано фільтром).", "Активно: ", "Збережено у словнику (розділу зараз немає в меню).",
        "Не застосовано: керуючі символи заборонені (словник не змінено).", "Не застосовано: / або \\ заборонені (словник не змінено).", "Вже цільова назва; словник синхронізовано.",
        "Не застосовано: оригінал відсутній або ім’я зайняте (словник не змінено).", "Збережено: оригіналу немає в меню; застосується при завантаженні мода.", "Вже англійською; синхронізовано.",
        "Назва вже збігається; синхронізовано.", "Повернено англійською і оновлено словник (назавжди).", "Перейменовано і збережено у словнику (назавжди).",
        "Помилка: дублікат назви або відмова SMF (словник не змінено).", "Немає незбережених змін"
    },
    // ar
    Lang{
        "اللغة", "نظرة عامة", "المجموع: ",
        "مترجم: ", "غير مترجم: ", "غير مطبق: ",
        "إجراءات", "تطبيق ({})", "فحص عناوين جديدة",
        "استعادة الكل للإنجليزية", "إعادة تحميل من الملف", " (جارٍ الفحص…)",
        "العناوين (Enter أو النقر خارج الحقل للتطبيق)", "تصفية (النص الأصلي أو المترجم)", "غير مترجم",
        "مترجم", "الكل", "[غير مطبق] ",
        "[مطلوب ترجمته] ", "[تم] ", "الأصل: ",
        "أدخل الترجمة (فارغ = الإنجليزية)", "تطبيق", "مسح",
        "تم الحفظ في القاموس (يبقى بعد إعادة التشغيل).", "تحذير: فشل حفظ القاموس (قد يكون الملف مستخدماً). التغييرات ستتراجع بعد إعادة التشغيل!", "فشل الحفظ: ستتراجع التغييرات بعد إعادة التشغيل!",
        "تمت معالجة {}: نجح {}.", "تمت معالجة {}: نجح {}، لم يُطبق {} (انظر الملاحظات).", "الفحص في الخلفية قيد التنفيذ، يرجى الانتظار…",
        "بدأ الفحص في الخلفية؛ ستُضاف العناوين الجديدة تلقائياً إلى القائمة.", "تعذر بدء الفحص (القاموس غير محمل). صحح ملف JSON ثم انقر إعادة التحميل.", "تمت استعادة {} عنوان إلى الإنجليزية ومسح ترجماتها (مع الاحتفاظ بالمفاتيح).",
        "تمت إعادة تحميل القاموس وتطبيقه (تمت إعادة ضبط الإدخالات غير المحفوظة).", "فشل قراءة/تحليل JSON للقاموس. القائمة لم تتغير؛ يرجى التحقق من الصيغة.", "الصف لم يُطبق (انظر الملاحظة).",
        "صف واحد لم يُطبق (انظر ملاحظته).", "القاموس فارغ (انقر فحص عناوين جديدة أو أضف عناصر في JSON).", "لا توجد عناوين غير مترجمة!",
        "لا توجد عناصر في هذه الفئة (أو مخفية بالتصفية).", "نشط: ", "محفوظ في القاموس (القسم غير موجود حالياً في القائمة).",
        "لم يُطبق: أحرف التحكم غير مسموحة (القاموس لم يتغير).", "لم يُطبق: / أو \\ غير مسموحين (القاموس لم يتغير).", "العنوان مطابق للهدف بالفعل؛ تمت مزامنة القاموس.",
        "لم يُطبق: الأصل غير موجود أو الاسم مستخدم (القاموس لم يتغير).", "محفوظ في القاموس: الأصل غير موجود في القائمة؛ سيُطبق عند تحميل المود.", "إنجليزي بالفعل؛ تمت المزامنة.",
        "العنوان مطابق بالفعل؛ تمت المزامنة.", "تمت الاستعادة للإنجليزية وتحديث القاموس (دائم).", "تمت إعادة التسمية والحفظ في القاموس (دائم).",
        "فشل: عنوان مكرر أو رفضه SMF (القاموس لم يتغير).", "لا توجد تغييرات غير محفوظة"
    },
};
