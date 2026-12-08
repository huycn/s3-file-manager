<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="hi" sourcelanguage="en">
<context>
    <name>QGuiApplication</name>
    <message>
        <source>QT_LAYOUT_DIRECTION</source>
        <translation>LTR</translation>
    </message>
</context>
<context>
    <name>s3fm::AddressBar</name>
    <message>
        <source>Computer</source>
        <translation>कंप्यूटर</translation>
    </message>
</context>
<context>
    <name>s3fm::BookmarksDialog</name>
    <message>
        <source>Manage Bookmarks</source>
        <translation>बुकमार्क प्रबंधित करें</translation>
    </message>
    <message>
        <source>Double-click a name or an address to change it.</source>
        <translation>बदलने के लिए किसी नाम या पते पर डबल-क्लिक करें।</translation>
    </message>
    <message>
        <source>Bookmarks</source>
        <translation>बुकमार्क</translation>
    </message>
    <message>
        <source>Name</source>
        <translation>नाम</translation>
    </message>
    <message>
        <source>Address</source>
        <translation>पता</translation>
    </message>
    <message>
        <source>Move &amp;Up</source>
        <translation>ऊपर ले जाएँ(&amp;U)</translation>
    </message>
    <message>
        <source>Move &amp;Down</source>
        <translation>नीचे ले जाएँ(&amp;D)</translation>
    </message>
    <message>
        <source>&amp;Remove</source>
        <translation>हटाएँ(&amp;R)</translation>
    </message>
    <message>
        <source>&quot;%1&quot; is not a valid address. Use a local path or an s3:// address.</source>
        <translation>&quot;%1&quot; मान्य पता नहीं है। स्थानीय पथ या s3:// पता उपयोग करें।</translation>
    </message>
</context>
<context>
    <name>s3fm::BucketCorsTab</name>
    <message>
        <source>Allowed origins</source>
        <translation>अनुमत ओरिजिन</translation>
    </message>
    <message>
        <source>Methods</source>
        <translation>मेथड</translation>
    </message>
    <message>
        <source>Allowed headers</source>
        <translation>अनुमत हेडर</translation>
    </message>
    <message>
        <source>Expose headers</source>
        <translation>एक्सपोज़ हेडर</translation>
    </message>
    <message>
        <source>Max age (s)</source>
        <translation>अधिकतम आयु (सेकंड)</translation>
    </message>
    <message>
        <source>ID</source>
        <translation>ID</translation>
    </message>
    <message>
        <source>A&amp;dd Rule</source>
        <translation>नियम जोड़ें(&amp;D)</translation>
    </message>
    <message>
        <source>&amp;Remove Rule</source>
        <translation>नियम हटाएँ(&amp;R)</translation>
    </message>
    <message>
        <source>Rules</source>
        <translation>नियम</translation>
    </message>
    <message>
        <source>JSON</source>
        <translation>JSON</translation>
    </message>
    <message>
        <source>Separate several values with commas. Methods: GET, PUT, POST, DELETE, HEAD. One &quot;*&quot; wildcard per origin or header is allowed.</source>
        <translation>कई मानों को अल्पविराम से अलग करें। मेथड: GET, PUT, POST, DELETE, HEAD. प्रति ओरिजिन या हेडर एक &quot;*&quot; वाइल्डकार्ड की अनुमति है।</translation>
    </message>
    <message>
        <source>&amp;Apply</source>
        <translation>लागू करें(&amp;A)</translation>
    </message>
    <message>
        <source>CORS configuration removed</source>
        <translation>CORS कॉन्फ़िगरेशन हटाया गया</translation>
    </message>
    <message>
        <source>CORS rules saved</source>
        <translation>CORS नियम सहेजे गए</translation>
    </message>
</context>
<context>
    <name>s3fm::BucketEncryptionTab</name>
    <message>
        <source>None</source>
        <translation>कोई नहीं</translation>
    </message>
    <message>
        <source>SSE-S3 (keys managed by S3)</source>
        <translation>SSE-S3 (S3 द्वारा प्रबंधित कुंजियाँ)</translation>
    </message>
    <message>
        <source>SSE-KMS (AWS KMS key)</source>
        <translation>SSE-KMS (AWS KMS कुंजी)</translation>
    </message>
    <message>
        <source>DSSE-KMS (dual-layer, AWS KMS key)</source>
        <translation>DSSE-KMS (दोहरी परत, AWS KMS कुंजी)</translation>
    </message>
    <message>
        <source>Default &amp;encryption:</source>
        <translation>डिफ़ॉल्ट एन्क्रिप्शन(&amp;E):</translation>
    </message>
    <message>
        <source>key id, ARN or alias (empty: aws/s3 managed key)</source>
        <translation>कुंजी ID, ARN या उपनाम (खाली: aws/s3 प्रबंधित कुंजी)</translation>
    </message>
    <message>
        <source>KMS &amp;key:</source>
        <translation>KMS कुंजी(&amp;K):</translation>
    </message>
    <message>
        <source>Use an S3 &amp;Bucket Key (fewer KMS requests, lower cost)</source>
        <translation>S3 बकेट कुंजी का उपयोग करें (कम KMS अनुरोध, कम लागत)(&amp;B)</translation>
    </message>
    <message>
        <source>Applies to objects written from now on that do not ask for their own encryption. Existing objects keep their encryption (rewrite them with Edit Objects to change it). AWS encrypts with SSE-S3 when nothing is set.</source>
        <translation>यह अब से लिखे जाने वाले उन ऑब्जेक्ट पर लागू होता है जो अपना एन्क्रिप्शन नहीं माँगते। मौजूदा ऑब्जेक्ट अपना एन्क्रिप्शन बनाए रखते हैं (इसे बदलने के लिए उन्हें &apos;ऑब्जेक्ट संपादित करें&apos; से फिर से लिखें)। कुछ भी सेट न होने पर AWS, SSE-S3 से एन्क्रिप्ट करता है।</translation>
    </message>
    <message>
        <source>Default encryption saved</source>
        <translation>डिफ़ॉल्ट एन्क्रिप्शन सहेजा गया</translation>
    </message>
</context>
<context>
    <name>s3fm::BucketLifecycleTab</name>
    <message>
        <source>ID</source>
        <translation>ID</translation>
    </message>
    <message>
        <source>Status</source>
        <translation>स्थिति</translation>
    </message>
    <message>
        <source>Applies to</source>
        <translation>किस पर लागू</translation>
    </message>
    <message>
        <source>Actions</source>
        <translation>क्रियाएँ</translation>
    </message>
    <message>
        <source>A&amp;dd…</source>
        <translation>जोड़ें(&amp;D)…</translation>
    </message>
    <message>
        <source>&amp;Edit…</source>
        <translation>संपादित करें(&amp;E)…</translation>
    </message>
    <message>
        <source>E&amp;nable/Disable</source>
        <translation>सक्षम/अक्षम करें(&amp;N)</translation>
    </message>
    <message>
        <source>&amp;Remove</source>
        <translation>हटाएँ(&amp;R)</translation>
    </message>
    <message>
        <source>Rules</source>
        <translation>नियम</translation>
    </message>
    <message>
        <source>JSON</source>
        <translation>JSON</translation>
    </message>
    <message>
        <source>Rules run once a day. JSON uses the format of &lt;tt&gt;aws s3api put-bucket-lifecycle-configuration&lt;/tt&gt;. S3-compatible services may ignore actions they do not support (MinIO needs remote tiers for transitions).</source>
        <translation>नियम दिन में एक बार चलते हैं। JSON, &lt;tt&gt;aws s3api put-bucket-lifecycle-configuration&lt;/tt&gt; के फ़ॉर्मेट का उपयोग करता है। S3-संगत सेवाएँ उन क्रियाओं को अनदेखा कर सकती हैं जिन्हें वे समर्थित नहीं करतीं (ट्रांज़िशन के लिए MinIO को रिमोट टियर चाहिए)।</translation>
    </message>
    <message>
        <source>&amp;Apply</source>
        <translation>लागू करें(&amp;A)</translation>
    </message>
    <message>
        <source>(generated)</source>
        <translation>(स्वतः जनित)</translation>
    </message>
    <message>
        <source>Enabled</source>
        <translation>सक्षम</translation>
    </message>
    <message>
        <source>Disabled</source>
        <translation>अक्षम</translation>
    </message>
    <message>
        <source>Rule changed; Apply saves the rules to the bucket.</source>
        <translation>नियम बदला गया; &apos;लागू करें&apos; नियमों को बकेट में सहेजता है।</translation>
    </message>
    <message>
        <source>Lifecycle configuration removed</source>
        <translation>लाइफ़साइकल कॉन्फ़िगरेशन हटाया गया</translation>
    </message>
    <message>
        <source>Lifecycle rules saved</source>
        <translation>लाइफ़साइकल नियम सहेजे गए</translation>
    </message>
</context>
<context>
    <name>s3fm::BucketObjectLockTab</name>
    <message>
        <source>&amp;Enable Object Lock…</source>
        <translation>ऑब्जेक्ट लॉक सक्षम करें(&amp;E)…</translation>
    </message>
    <message>
        <source>None</source>
        <translation>कोई नहीं</translation>
    </message>
    <message>
        <source>Governance (users with special permission can remove it)</source>
        <translation>गवर्नेंस (विशेष अनुमति वाले उपयोगकर्ता इसे हटा सकते हैं)</translation>
    </message>
    <message>
        <source>Compliance (nobody can remove it, not even the root account)</source>
        <translation>कंप्लायंस (कोई भी इसे नहीं हटा सकता, रूट खाता भी नहीं)</translation>
    </message>
    <message>
        <source>Default &amp;retention:</source>
        <translation>डिफ़ॉल्ट रिटेंशन(&amp;R):</translation>
    </message>
    <message>
        <source>days</source>
        <translation>दिन</translation>
    </message>
    <message>
        <source>years</source>
        <translation>वर्ष</translation>
    </message>
    <message>
        <source>&amp;Period:</source>
        <translation>अवधि(&amp;P):</translation>
    </message>
    <message>
        <source>New object versions get the default retention unless the upload sets its own. Retained versions cannot be deleted or overwritten until the period ends.</source>
        <translation>नए ऑब्जेक्ट संस्करणों को डिफ़ॉल्ट रिटेंशन मिलता है, जब तक कि अपलोड अपना रिटेंशन सेट न करे। रिटेन किए गए संस्करण अवधि समाप्त होने तक न हटाए जा सकते हैं, न ओवरराइट किए जा सकते हैं।</translation>
    </message>
    <message>
        <source>Enable Object Lock</source>
        <translation>ऑब्जेक्ट लॉक सक्षम करें</translation>
    </message>
    <message>
        <source>Enable Object Lock on %1? This cannot be undone, and versioning stays enabled for good. (Some services only allow it when the bucket is created.)</source>
        <translation>%1 पर ऑब्जेक्ट लॉक सक्षम करें? इसे पूर्ववत नहीं किया जा सकता, और वर्शनिंग हमेशा के लिए सक्षम रहेगी। (कुछ सेवाएँ इसे केवल बकेट बनाते समय ही अनुमति देती हैं।)</translation>
    </message>
    <message>
        <source>Object Lock enabled</source>
        <translation>ऑब्जेक्ट लॉक सक्षम किया गया</translation>
    </message>
    <message numerus="yes">
        <source>%n day(s)</source>
        <translation>
            <numerusform>%n दिन</numerusform>
            <numerusform>%n दिन</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>%n year(s)</source>
        <translation>
            <numerusform>%n वर्ष</numerusform>
            <numerusform>%n वर्ष</numerusform>
        </translation>
    </message>
    <message>
        <source>Object Lock</source>
        <translation>ऑब्जेक्ट लॉक</translation>
    </message>
    <message>
        <source>Compliance-mode retention cannot be shortened or removed by anyone. New versions will be undeletable for %1. Continue?</source>
        <translation>कंप्लायंस-मोड रिटेंशन को कोई भी छोटा या हटा नहीं सकता। नए संस्करण %1 तक हटाए नहीं जा सकेंगे। जारी रखें?</translation>
    </message>
    <message>
        <source>Default retention saved</source>
        <translation>डिफ़ॉल्ट रिटेंशन सहेजा गया</translation>
    </message>
    <message>
        <source>Object Lock is enabled on this bucket.</source>
        <translation>इस बकेट पर ऑब्जेक्ट लॉक सक्षम है।</translation>
    </message>
    <message>
        <source>Object Lock is not enabled on this bucket.</source>
        <translation>इस बकेट पर ऑब्जेक्ट लॉक सक्षम नहीं है।</translation>
    </message>
</context>
<context>
    <name>s3fm::BucketOverviewTab</name>
    <message>
        <source>Name</source>
        <translation>नाम</translation>
    </message>
    <message>
        <source>Region</source>
        <translation>क्षेत्र</translation>
    </message>
    <message>
        <source>Created</source>
        <translation>बनाया गया</translation>
    </message>
    <message>
        <source>Owner</source>
        <translation>स्वामी</translation>
    </message>
    <message>
        <source>Bucket owner enforced (ACLs disabled)</source>
        <translation>बकेट स्वामी लागू (ACL अक्षम)</translation>
    </message>
    <message>
        <source>Bucket owner preferred</source>
        <translation>बकेट स्वामी को प्राथमिकता</translation>
    </message>
    <message>
        <source>Object writer</source>
        <translation>ऑब्जेक्ट लेखक</translation>
    </message>
    <message>
        <source>Object ownership</source>
        <translation>ऑब्जेक्ट स्वामित्व</translation>
    </message>
    <message>
        <source>ARN</source>
        <translation>ARN</translation>
    </message>
    <message>
        <source>URL</source>
        <translation>URL</translation>
    </message>
</context>
<context>
    <name>s3fm::BucketPolicyTab</name>
    <message>
        <source>&amp;Templates</source>
        <translation>टेम्पलेट(&amp;T)</translation>
    </message>
    <message>
        <source>Bucket Policy</source>
        <translation>बकेट पॉलिसी</translation>
    </message>
    <message>
        <source>Replace the current text with the template?</source>
        <translation>मौजूदा टेक्स्ट को टेम्पलेट से बदलें?</translation>
    </message>
    <message>
        <source>&amp;Format</source>
        <translation>फ़ॉर्मेट करें(&amp;F)</translation>
    </message>
    <message>
        <source>No bucket policy. Pick a template or paste a policy document.</source>
        <translation>कोई बकेट पॉलिसी नहीं। कोई टेम्पलेट चुनें या पॉलिसी दस्तावेज़ पेस्ट करें।</translation>
    </message>
    <message>
        <source>&amp;Delete Policy…</source>
        <translation>पॉलिसी हटाएँ(&amp;D)…</translation>
    </message>
    <message>
        <source>&amp;Apply</source>
        <translation>लागू करें(&amp;A)</translation>
    </message>
    <message>
        <source>Cannot format: %1</source>
        <translation>फ़ॉर्मेट नहीं किया जा सका: %1</translation>
    </message>
    <message>
        <source>No policy.</source>
        <translation>कोई पॉलिसी नहीं।</translation>
    </message>
    <message>
        <source>No problems found.</source>
        <translation>कोई समस्या नहीं मिली।</translation>
    </message>
    <message>
        <source>Delete the bucket policy of %1?</source>
        <translation>%1 की बकेट पॉलिसी हटाएँ?</translation>
    </message>
    <message>
        <source>Bucket policy deleted</source>
        <translation>बकेट पॉलिसी हटाई गई</translation>
    </message>
    <message>
        <source>Fix the errors in the policy first: %1</source>
        <translation>पहले पॉलिसी की त्रुटियाँ ठीक करें: %1</translation>
    </message>
    <message>
        <source>This policy grants access to everyone on the internet. Apply it anyway?</source>
        <translation>यह पॉलिसी इंटरनेट पर सभी को एक्सेस देती है। फिर भी लागू करें?</translation>
    </message>
    <message>
        <source>Bucket policy saved</source>
        <translation>बकेट पॉलिसी सहेजी गई</translation>
    </message>
</context>
<context>
    <name>s3fm::BucketPropertiesDialog</name>
    <message>
        <source>Bucket Properties — %1</source>
        <translation>बकेट गुण — %1</translation>
    </message>
    <message>
        <source>Overview</source>
        <translation>अवलोकन</translation>
    </message>
    <message>
        <source>Versioning</source>
        <translation>वर्शनिंग</translation>
    </message>
    <message>
        <source>Encryption</source>
        <translation>एन्क्रिप्शन</translation>
    </message>
    <message>
        <source>Lifecycle</source>
        <translation>लाइफ़साइकल</translation>
    </message>
    <message>
        <source>CORS</source>
        <translation>CORS</translation>
    </message>
    <message>
        <source>Policy</source>
        <translation>पॉलिसी</translation>
    </message>
    <message>
        <source>Public Access</source>
        <translation>सार्वजनिक एक्सेस</translation>
    </message>
    <message>
        <source>Tags</source>
        <translation>टैग</translation>
    </message>
    <message>
        <source>Website</source>
        <translation>वेबसाइट</translation>
    </message>
    <message>
        <source>Object Lock</source>
        <translation>ऑब्जेक्ट लॉक</translation>
    </message>
    <message>
        <source>Statistics</source>
        <translation>आँकड़े</translation>
    </message>
    <message>
        <source>%1: not supported by this endpoint</source>
        <translation>%1: यह एंडपॉइंट समर्थित नहीं करता</translation>
    </message>
</context>
<context>
    <name>s3fm::BucketPublicAccessTab</name>
    <message>
        <source>Block &amp;all public access</source>
        <translation>सभी सार्वजनिक एक्सेस ब्लॉक करें(&amp;A)</translation>
    </message>
    <message>
        <source>Block public access granted through new ACLs</source>
        <translation>नए ACL के माध्यम से दिया गया सार्वजनिक एक्सेस ब्लॉक करें</translation>
    </message>
    <message>
        <source>Ignore public access granted through any ACL</source>
        <translation>किसी भी ACL के माध्यम से दिए गए सार्वजनिक एक्सेस को अनदेखा करें</translation>
    </message>
    <message>
        <source>Block public access granted through new bucket policies</source>
        <translation>नई बकेट पॉलिसी के माध्यम से दिया गया सार्वजनिक एक्सेस ब्लॉक करें</translation>
    </message>
    <message>
        <source>Restrict access to buckets with public policies to AWS services and the owner&apos;s account</source>
        <translation>सार्वजनिक पॉलिसी वाले बकेट तक एक्सेस को AWS सेवाओं और स्वामी के खाते तक सीमित करें</translation>
    </message>
    <message>
        <source>Account-level settings apply as well and win over these. Turning blocks off does not make anything public by itself.</source>
        <translation>खाता-स्तर की सेटिंग्स भी लागू होती हैं और इन पर प्राथमिकता रखती हैं। ब्लॉक बंद करने से अपने-आप कुछ भी सार्वजनिक नहीं होता।</translation>
    </message>
    <message>
        <source>Public Access</source>
        <translation>सार्वजनिक एक्सेस</translation>
    </message>
    <message>
        <source>Allow public access settings on %1? Objects can then become public through ACLs or the bucket policy.</source>
        <translation>%1 पर सार्वजनिक एक्सेस सेटिंग्स की अनुमति दें? तब ऑब्जेक्ट ACL या बकेट पॉलिसी के माध्यम से सार्वजनिक हो सकते हैं।</translation>
    </message>
    <message>
        <source>Public access settings saved</source>
        <translation>सार्वजनिक एक्सेस सेटिंग्स सहेजी गईं</translation>
    </message>
</context>
<context>
    <name>s3fm::BucketStatisticsTab</name>
    <message>
        <source>Key prefix:</source>
        <translation>कुंजी प्रीफ़िक्स:</translation>
    </message>
    <message>
        <source>(whole bucket)</source>
        <translation>(पूरा बकेट)</translation>
    </message>
    <message>
        <source>&amp;Calculate</source>
        <translation>गणना करें(&amp;C)</translation>
    </message>
    <message>
        <source>Category</source>
        <translation>श्रेणी</translation>
    </message>
    <message>
        <source>Objects</source>
        <translation>ऑब्जेक्ट</translation>
    </message>
    <message>
        <source>Size</source>
        <translation>आकार</translation>
    </message>
    <message>
        <source>Counted by listing every object version (one request per 1000 keys), which takes a while on large buckets. For buckets with millions of objects, S3 Storage Lens or the CloudWatch metrics BucketSizeBytes/NumberOfObjects are faster (updated daily).</source>
        <translation>हर ऑब्जेक्ट संस्करण को सूचीबद्ध करके गिना जाता है (प्रति 1000 कुंजियों पर एक अनुरोध), जिसमें बड़े बकेट पर समय लगता है। लाखों ऑब्जेक्ट वाले बकेट के लिए S3 Storage Lens या CloudWatch मेट्रिक्स BucketSizeBytes/NumberOfObjects तेज़ हैं (प्रतिदिन अपडेट होते हैं)।</translation>
    </message>
    <message>
        <source>&amp;Cancel</source>
        <translation>रद्द करें(&amp;C)</translation>
    </message>
    <message>
        <source>Counting…</source>
        <translation>गिनती हो रही है…</translation>
    </message>
    <message>
        <source>%1 bytes</source>
        <translation>%1 बाइट</translation>
    </message>
    <message>
        <source>Current objects</source>
        <translation>वर्तमान ऑब्जेक्ट</translation>
    </message>
    <message>
        <source>Noncurrent versions</source>
        <translation>गैर-वर्तमान संस्करण</translation>
    </message>
    <message>
        <source>Delete markers</source>
        <translation>डिलीट मार्कर</translation>
    </message>
    <message>
        <source>All versions</source>
        <translation>सभी संस्करण</translation>
    </message>
    <message>
        <source>Incomplete multipart uploads</source>
        <translation>अधूरे मल्टीपार्ट अपलोड</translation>
    </message>
    <message>
        <source>Done.</source>
        <translation>पूर्ण।</translation>
    </message>
    <message>
        <source>Cancelled: partial counts.</source>
        <translation>रद्द किया गया: आंशिक गिनती।</translation>
    </message>
</context>
<context>
    <name>s3fm::BucketTab</name>
    <message>
        <source>&amp;Apply</source>
        <translation>लागू करें(&amp;A)</translation>
    </message>
    <message>
        <source>Applying…</source>
        <translation>लागू किया जा रहा है…</translation>
    </message>
    <message>
        <source>Counting… %L1 items</source>
        <translation>गिनती हो रही है… %L1 आइटम</translation>
    </message>
</context>
<context>
    <name>s3fm::BucketTagsTab</name>
    <message>
        <source>Key</source>
        <translation>कुंजी</translation>
    </message>
    <message>
        <source>Value</source>
        <translation>मान</translation>
    </message>
    <message>
        <source>Up to 50 tags; used for cost allocation and access control. Object tags are separate (Edit Objects).</source>
        <translation>अधिकतम 50 टैग; लागत आवंटन और एक्सेस नियंत्रण के लिए उपयोग होते हैं। ऑब्जेक्ट टैग अलग होते हैं (ऑब्जेक्ट संपादित करें)।</translation>
    </message>
    <message>
        <source>Tags saved</source>
        <translation>टैग सहेजे गए</translation>
    </message>
</context>
<context>
    <name>s3fm::BucketVersioningTab</name>
    <message>
        <source>Versioning:</source>
        <translation>वर्शनिंग:</translation>
    </message>
    <message>
        <source>MFA delete:</source>
        <translation>MFA डिलीट:</translation>
    </message>
    <message>
        <source>With versioning, overwriting or deleting an object keeps the old data as a noncurrent version (billed as storage). Versioning cannot be turned off once enabled, only suspended: existing versions stay. MFA delete can only be changed by the root account through the API/CLI.</source>
        <translation>वर्शनिंग के साथ, किसी ऑब्जेक्ट को ओवरराइट करने या हटाने पर पुराना डेटा गैर-वर्तमान संस्करण के रूप में रहता है (स्टोरेज के रूप में बिल किया जाता है)। एक बार सक्षम होने के बाद वर्शनिंग बंद नहीं की जा सकती, केवल निलंबित की जा सकती है: मौजूदा संस्करण बने रहते हैं। MFA डिलीट को केवल रूट खाता API/CLI के माध्यम से बदल सकता है।</translation>
    </message>
    <message>
        <source>&amp;Enable Versioning</source>
        <translation>वर्शनिंग सक्षम करें(&amp;E)</translation>
    </message>
    <message>
        <source>&amp;Suspend Versioning</source>
        <translation>वर्शनिंग निलंबित करें(&amp;S)</translation>
    </message>
    <message>
        <source>Versioning enabled</source>
        <translation>वर्शनिंग सक्षम की गई</translation>
    </message>
    <message>
        <source>Suspend Versioning</source>
        <translation>वर्शनिंग निलंबित करें</translation>
    </message>
    <message>
        <source>Suspend versioning on %1? New writes replace objects again; existing versions are kept.</source>
        <translation>%1 पर वर्शनिंग निलंबित करें? नए लेखन फिर से ऑब्जेक्ट को बदल देंगे; मौजूदा संस्करण रखे जाएँगे।</translation>
    </message>
    <message>
        <source>Versioning suspended</source>
        <translation>वर्शनिंग निलंबित की गई</translation>
    </message>
    <message>
        <source>Disabled (never enabled)</source>
        <translation>अक्षम (कभी सक्षम नहीं की गई)</translation>
    </message>
    <message>
        <source>Enabled</source>
        <translation>सक्षम</translation>
    </message>
    <message>
        <source>Suspended</source>
        <translation>निलंबित</translation>
    </message>
    <message>
        <source>Disabled</source>
        <translation>अक्षम</translation>
    </message>
</context>
<context>
    <name>s3fm::BucketWebsiteTab</name>
    <message>
        <source>Enable static &amp;website hosting</source>
        <translation>स्टैटिक वेबसाइट होस्टिंग सक्षम करें(&amp;W)</translation>
    </message>
    <message>
        <source>&amp;Host a website</source>
        <translation>वेबसाइट होस्ट करें(&amp;H)</translation>
    </message>
    <message>
        <source>&amp;Index document:</source>
        <translation>इंडेक्स दस्तावेज़(&amp;I):</translation>
    </message>
    <message>
        <source>optional, e.g. error.html</source>
        <translation>वैकल्पिक, जैसे error.html</translation>
    </message>
    <message>
        <source>&amp;Error document:</source>
        <translation>त्रुटि दस्तावेज़(&amp;E):</translation>
    </message>
    <message>
        <source>Optional redirection rules (JSON array), e.g.
[{&quot;Condition&quot;: {&quot;KeyPrefixEquals&quot;: &quot;docs/&quot;},
  &quot;Redirect&quot;: {&quot;ReplaceKeyPrefixWith&quot;: &quot;documents/&quot;}}]</source>
        <translation>वैकल्पिक रीडायरेक्शन नियम (JSON array), जैसे
[{&quot;Condition&quot;: {&quot;KeyPrefixEquals&quot;: &quot;docs/&quot;},
  &quot;Redirect&quot;: {&quot;ReplaceKeyPrefixWith&quot;: &quot;documents/&quot;}}]</translation>
    </message>
    <message>
        <source>&amp;Routing rules:</source>
        <translation>रूटिंग नियम(&amp;R):</translation>
    </message>
    <message>
        <source>Redirec&amp;t all requests to another host</source>
        <translation>सभी अनुरोधों को दूसरे होस्ट पर रीडायरेक्ट करें(&amp;T)</translation>
    </message>
    <message>
        <source>e.g. www.example.com</source>
        <translation>जैसे www.example.com</translation>
    </message>
    <message>
        <source>Host &amp;name:</source>
        <translation>होस्ट नाम(&amp;N):</translation>
    </message>
    <message>
        <source>Same as the request</source>
        <translation>अनुरोध के समान</translation>
    </message>
    <message>
        <source>&amp;Protocol:</source>
        <translation>प्रोटोकॉल(&amp;P):</translation>
    </message>
    <message>
        <source>Website endpoints serve objects over plain HTTP and only objects that are publicly readable (bucket policy, public access block).</source>
        <translation>वेबसाइट एंडपॉइंट ऑब्जेक्ट को सादे HTTP पर परोसते हैं और केवल वही ऑब्जेक्ट जो सार्वजनिक रूप से पढ़े जा सकते हैं (बकेट पॉलिसी, सार्वजनिक एक्सेस ब्लॉक)।</translation>
    </message>
    <message>
        <source>&amp;Apply</source>
        <translation>लागू करें(&amp;A)</translation>
    </message>
    <message>
        <source>Website endpoint: &lt;a href=&quot;%1&quot;&gt;%1&lt;/a&gt;</source>
        <translation>वेबसाइट एंडपॉइंट: &lt;a href=&quot;%1&quot;&gt;%1&lt;/a&gt;</translation>
    </message>
    <message>
        <source>Website configuration saved</source>
        <translation>वेबसाइट कॉन्फ़िगरेशन सहेजा गया</translation>
    </message>
    <message>
        <source>Website hosting disabled</source>
        <translation>वेबसाइट होस्टिंग अक्षम की गई</translation>
    </message>
</context>
<context>
    <name>s3fm::CommandLine</name>
    <message>
        <source>Dual-panel file manager for Amazon S3 and S3-compatible storage.</source>
        <translation>Amazon S3 और S3-संगत स्टोरेज के लिए दो-पैनल फ़ाइल मैनेजर।</translation>
    </message>
    <message>
        <source>Open &lt;location&gt; in the left panel.</source>
        <translation>&lt;location&gt; को बाएँ पैनल में खोलें।</translation>
    </message>
    <message>
        <source>Open &lt;location&gt; in the right panel.</source>
        <translation>&lt;location&gt; को दाएँ पैनल में खोलें।</translation>
    </message>
    <message>
        <source>Open the locations in new tabs, keeping the tabs of the last session.</source>
        <translation>स्थानों को नए टैब में खोलें और पिछले सत्र के टैब रखें।</translation>
    </message>
    <message>
        <source>Connection (name or id) for s3://bucket/… addresses that do not name one.</source>
        <translation>उन s3://bucket/… पतों के लिए कनेक्शन (नाम या id) जिनमें कोई कनेक्शन नहीं दिया गया है।</translation>
    </message>
    <message>
        <source>Location for the left panel: a local folder or file, s3://bucket/prefix, s3://&lt;connection&gt;/&lt;bucket&gt;/&lt;prefix&gt;, or an https:// URL of an S3 bucket or object.</source>
        <translation>बाएँ पैनल का स्थान: कोई स्थानीय फ़ोल्डर या फ़ाइल, s3://bucket/prefix, s3://&lt;connection&gt;/&lt;bucket&gt;/&lt;prefix&gt;, या किसी S3 बकेट या ऑब्जेक्ट का https:// URL।</translation>
    </message>
    <message>
        <source>Location for the right panel.</source>
        <translation>दाएँ पैनल का स्थान।</translation>
    </message>
    <message>
        <source>Too many locations: %1</source>
        <translation>बहुत अधिक स्थान: %1</translation>
    </message>
    <message>
        <source>Empty location</source>
        <translation>खाली स्थान</translation>
    </message>
    <message>
        <source>No connection named &quot;%1&quot;</source>
        <translation>&quot;%1&quot; नाम का कोई कनेक्शन नहीं है</translation>
    </message>
    <message>
        <source>%1 needs an S3 connection; add one in Connections &gt; Manage Connections.</source>
        <translation>%1 के लिए S3 कनेक्शन चाहिए; कनेक्शन &gt; कनेक्शन प्रबंधित करें में एक जोड़ें।</translation>
    </message>
    <message>
        <source>Not an S3 address: %1</source>
        <translation>S3 पता नहीं है: %1</translation>
    </message>
    <message>
        <source>Not a local file URL: %1</source>
        <translation>स्थानीय फ़ाइल का URL नहीं है: %1</translation>
    </message>
    <message>
        <source>Invalid location: %1</source>
        <translation>अमान्य स्थान: %1</translation>
    </message>
    <message>
        <source>No such file or folder: %1</source>
        <translation>ऐसी कोई फ़ाइल या फ़ोल्डर नहीं: %1</translation>
    </message>
</context>
<context>
    <name>s3fm::CommandPalette</name>
    <message>
        <source>Type a command, bookmark or folder</source>
        <translation>कोई कमांड, बुकमार्क या फ़ोल्डर लिखें</translation>
    </message>
    <message>
        <source>Command palette</source>
        <translation>कमांड पैलेट</translation>
    </message>
    <message>
        <source>Matches</source>
        <translation>मिलान</translation>
    </message>
</context>
<context>
    <name>s3fm::Compare</name>
    <message>
        <source>only here</source>
        <translation>केवल यहाँ</translation>
    </message>
    <message>
        <source>newer</source>
        <translation>नया</translation>
    </message>
    <message>
        <source>older</source>
        <translation>पुराना</translation>
    </message>
    <message>
        <source>different</source>
        <translation>भिन्न</translation>
    </message>
    <message>
        <source>identical</source>
        <translation>समान</translation>
    </message>
    <message>
        <source>same size and time</source>
        <translation>समान आकार और समय</translation>
    </message>
    <message>
        <source>file vs. folder</source>
        <translation>फ़ाइल/फ़ोल्डर</translation>
    </message>
    <message>
        <source>Missing in the other panel.</source>
        <translation>दूसरे पैनल में मौजूद नहीं है।</translation>
    </message>
    <message>
        <source>Differs from the other panel and is newer.</source>
        <translation>दूसरे पैनल से भिन्न है और नया है।</translation>
    </message>
    <message>
        <source>Differs from the other panel and is older.</source>
        <translation>दूसरे पैनल से भिन्न है और पुराना है।</translation>
    </message>
    <message>
        <source>Differs from the other panel.</source>
        <translation>दूसरे पैनल से भिन्न है।</translation>
    </message>
    <message>
        <source>Same content as in the other panel.</source>
        <translation>सामग्री दूसरे पैनल के समान है।</translation>
    </message>
    <message>
        <source>Same size and time as in the other panel.</source>
        <translation>आकार और समय दूसरे पैनल के समान हैं।</translation>
    </message>
    <message>
        <source>The other panel has a file where this is a folder, or the other way round.</source>
        <translation>एक ओर फ़ाइल है और दूसरी ओर फ़ोल्डर।</translation>
    </message>
    <message>
        <source>The content differs.</source>
        <translation>सामग्री भिन्न है।</translation>
    </message>
    <message>
        <source>The content could not be checked.</source>
        <translation>सामग्री की जाँच नहीं हो सकी।</translation>
    </message>
    <message numerus="yes">
        <source>%n only here</source>
        <translation>
            <numerusform>केवल यहाँ: %n</numerusform>
            <numerusform>केवल यहाँ: %n</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>%n newer</source>
        <translation>
            <numerusform>नए: %n</numerusform>
            <numerusform>नए: %n</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>%n older</source>
        <translation>
            <numerusform>पुराने: %n</numerusform>
            <numerusform>पुराने: %n</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>%n different</source>
        <translation>
            <numerusform>भिन्न: %n</numerusform>
            <numerusform>भिन्न: %n</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>%n identical</source>
        <translation>
            <numerusform>समान: %n</numerusform>
            <numerusform>समान: %n</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>%n not verified</source>
        <translation>
            <numerusform>असत्यापित: %n</numerusform>
            <numerusform>असत्यापित: %n</numerusform>
        </translation>
    </message>
    <message>
        <source>nothing to compare</source>
        <translation>तुलना के लिए कुछ नहीं</translation>
    </message>
    <message>
        <source>, </source>
        <comment>list separator in the comparison summary</comment>
        <translation>, </translation>
    </message>
</context>
<context>
    <name>s3fm::CompareDialog</name>
    <message>
        <source>Compare Panels</source>
        <translation>पैनलों की तुलना</translation>
    </message>
    <message>
        <source>Compare modification &amp;times</source>
        <translation>संशोधन समय की तुलना करें(&amp;T)</translation>
    </message>
    <message>
        <source> s</source>
        <comment>seconds</comment>
        <translation> से.</translation>
    </message>
    <message>
        <source>T&amp;olerance:</source>
        <translation>सहनशीलता(&amp;O):</translation>
    </message>
    <message>
        <source>Compare the &amp;content of files with the same size</source>
        <translation>समान आकार वाली फ़ाइलों की सामग्री की तुलना करें(&amp;C)</translation>
    </message>
    <message>
        <source>&lt;small&gt;Local files are read. S3 objects are compared by ETag (the MD5 sum of single-part uploads) and stored checksums; when the ETag alone does not tell, one or two requests per object are needed.&lt;/small&gt;</source>
        <translation>&lt;small&gt;स्थानीय फ़ाइलें पढ़ी जाती हैं। S3 ऑब्जेक्ट की तुलना ETag (एकल-भाग अपलोड का MD5 योग) और संग्रहीत चेकसम से की जाती है; जब केवल ETag से पता न चले, तो प्रति ऑब्जेक्ट एक या दो अनुरोध आवश्यक होते हैं।&lt;/small&gt;</translation>
    </message>
    <message>
        <source>Mark &amp;folders that exist on one side only</source>
        <translation>केवल एक ओर मौजूद फ़ोल्डरों को चिह्नित करें(&amp;F)</translation>
    </message>
    <message>
        <source>&lt;small&gt;Only the listings shown are compared, not the contents of folders. Items missing on the other side, newer, or different are selected in both panels, ready to copy with F5. S3 times are upload times.&lt;/small&gt;</source>
        <translation>&lt;small&gt;केवल दिखाई गई सूचियों की तुलना होती है, फ़ोल्डरों की सामग्री की नहीं। दूसरी ओर अनुपस्थित, नए या भिन्न आइटम दोनों पैनलों में चुने जाते हैं, F5 से कॉपी करने के लिए तैयार। S3 के समय अपलोड के समय हैं।&lt;/small&gt;</translation>
    </message>
    <message>
        <source>Compare</source>
        <translation>तुलना करें</translation>
    </message>
</context>
<context>
    <name>s3fm::ConflictDialog</name>
    <message>
        <source>File already exists</source>
        <translation>फ़ाइल पहले से मौजूद है</translation>
    </message>
    <message>
        <source>&lt;b&gt;%1&lt;/b&gt; already exists in the destination. Overwrite it?</source>
        <translation>&lt;b&gt;%1&lt;/b&gt; गंतव्य में पहले से मौजूद है। इसे ओवरराइट करें?</translation>
    </message>
    <message>
        <source>New:</source>
        <translation>नई:</translation>
    </message>
    <message>
        <source>Existing:</source>
        <translation>मौजूदा:</translation>
    </message>
    <message>
        <source>The new file is newer.</source>
        <translation>नई फ़ाइल अधिक नई है।</translation>
    </message>
    <message>
        <source>The existing file is newer or as old.</source>
        <translation>मौजूदा फ़ाइल अधिक नई है या उतनी ही पुरानी है।</translation>
    </message>
    <message>
        <source>Both have the same size.</source>
        <translation>दोनों का आकार समान है।</translation>
    </message>
    <message>
        <source>The sizes differ.</source>
        <translation>आकार अलग-अलग हैं।</translation>
    </message>
    <message>
        <source>&amp;Apply to all remaining conflicts of this transfer</source>
        <translation>इस ट्रांसफ़र के सभी शेष टकरावों पर लागू करें(&amp;A)</translation>
    </message>
    <message>
        <source>&amp;Overwrite</source>
        <translation>ओवरराइट करें(&amp;O)</translation>
    </message>
    <message>
        <source>&amp;Skip</source>
        <translation>छोड़ें(&amp;S)</translation>
    </message>
    <message>
        <source>&amp;Keep Both</source>
        <translation>दोनों रखें(&amp;K)</translation>
    </message>
    <message>
        <source>Copy under a new name such as &quot;name (2).ext&quot;</source>
        <translation>&quot;name (2).ext&quot; जैसे नए नाम से कॉपी करें</translation>
    </message>
    <message>
        <source>If &amp;Newer</source>
        <translation>यदि नई हो(&amp;N)</translation>
    </message>
    <message>
        <source>Overwrite only if the new file is newer, otherwise skip</source>
        <translation>केवल तभी ओवरराइट करें जब नई फ़ाइल अधिक नई हो, अन्यथा छोड़ें</translation>
    </message>
    <message>
        <source>If Si&amp;ze Differs</source>
        <translation>यदि आकार अलग हो(&amp;Z)</translation>
    </message>
    <message>
        <source>Overwrite only if the sizes differ, otherwise skip</source>
        <translation>केवल तभी ओवरराइट करें जब आकार अलग हों, अन्यथा छोड़ें</translation>
    </message>
    <message>
        <source>Cancel Transfer</source>
        <translation>ट्रांसफ़र रद्द करें</translation>
    </message>
</context>
<context>
    <name>s3fm::ConnectionDialog</name>
    <message>
        <source>Connections</source>
        <translation>कनेक्शन</translation>
    </message>
    <message>
        <source>Add</source>
        <translation>जोड़ें</translation>
    </message>
    <message>
        <source>Duplicate</source>
        <translation>डुप्लिकेट बनाएँ</translation>
    </message>
    <message>
        <source>Delete</source>
        <translation>हटाएँ</translation>
    </message>
    <message>
        <source>Import AWS Profiles…</source>
        <translation>AWS प्रोफ़ाइल आयात करें…</translation>
    </message>
    <message>
        <source>Create connections for the profiles in %1</source>
        <translation>%1 में मौजूद प्रोफ़ाइलों के लिए कनेक्शन बनाएँ</translation>
    </message>
    <message>
        <source>Connection</source>
        <translation>कनेक्शन</translation>
    </message>
    <message>
        <source>&amp;Name:</source>
        <translation>नाम(&amp;N):</translation>
    </message>
    <message>
        <source>Used in addresses such as s3://&lt;id&gt;/bucket/key. Cannot be changed after saving.</source>
        <translation>s3://&lt;id&gt;/bucket/key जैसे पतों में उपयोग होता है। सहेजने के बाद बदला नहीं जा सकता।</translation>
    </message>
    <message>
        <source>&amp;ID:</source>
        <translation>ID(&amp;I):</translation>
    </message>
    <message>
        <source>&amp;Provider:</source>
        <translation>प्रदाता(&amp;P):</translation>
    </message>
    <message>
        <source>Leave empty for Amazon S3</source>
        <translation>Amazon S3 के लिए खाली छोड़ें</translation>
    </message>
    <message>
        <source>&amp;Endpoint URL:</source>
        <translation>एंडपॉइंट URL(&amp;E):</translation>
    </message>
    <message>
        <source>&amp;Region:</source>
        <translation>क्षेत्र(&amp;R):</translation>
    </message>
    <message>
        <source>Automatic</source>
        <translation>स्वचालित</translation>
    </message>
    <message>
        <source>Virtual-hosted (bucket.host)</source>
        <translation>वर्चुअल-होस्टेड (bucket.host)</translation>
    </message>
    <message>
        <source>Path style (host/bucket)</source>
        <translation>पाथ स्टाइल (host/bucket)</translation>
    </message>
    <message>
        <source>&amp;Addressing:</source>
        <translation>एड्रेसिंग(&amp;A):</translation>
    </message>
    <message>
        <source>Credentials</source>
        <translation>क्रेडेंशियल</translation>
    </message>
    <message>
        <source>Access key and secret</source>
        <translation>एक्सेस कुंजी और सीक्रेट</translation>
    </message>
    <message>
        <source>AWS profile (~/.aws)</source>
        <translation>AWS प्रोफ़ाइल (~/.aws)</translation>
    </message>
    <message>
        <source>Environment variables</source>
        <translation>एनवायरनमेंट वेरिएबल</translation>
    </message>
    <message>
        <source>Default AWS credential chain</source>
        <translation>डिफ़ॉल्ट AWS क्रेडेंशियल चेन</translation>
    </message>
    <message>
        <source>Anonymous (public buckets)</source>
        <translation>अनाम (सार्वजनिक बकेट)</translation>
    </message>
    <message>
        <source>Access key ID:</source>
        <translation>एक्सेस कुंजी ID:</translation>
    </message>
    <message>
        <source>Show</source>
        <translation>दिखाएँ</translation>
    </message>
    <message>
        <source>Secret access key:</source>
        <translation>सीक्रेट एक्सेस कुंजी:</translation>
    </message>
    <message>
        <source>Optional (temporary credentials)</source>
        <translation>वैकल्पिक (अस्थायी क्रेडेंशियल)</translation>
    </message>
    <message>
        <source>Session token:</source>
        <translation>सत्र टोकन:</translation>
    </message>
    <message>
        <source>Secrets are stored in the system keychain, never in settings files.</source>
        <translation>सीक्रेट सिस्टम कीचेन में संग्रहीत होते हैं, कभी भी सेटिंग्स फ़ाइलों में नहीं।</translation>
    </message>
    <message>
        <source>Profile:</source>
        <translation>प्रोफ़ाइल:</translation>
    </message>
    <message>
        <source>Supports static keys, SSO, assume-role (role_arn / source_profile) and credential_process profiles.</source>
        <translation>स्टैटिक कुंजियों, SSO, assume-role (role_arn / source_profile) और credential_process प्रोफ़ाइलों का समर्थन करता है।</translation>
    </message>
    <message>
        <source>Advanced</source>
        <translation>उन्नत</translation>
    </message>
    <message>
        <source>Verify TLS certificates</source>
        <translation>TLS प्रमाणपत्र सत्यापित करें</translation>
    </message>
    <message>
        <source>System certificates</source>
        <translation>सिस्टम प्रमाणपत्र</translation>
    </message>
    <message>
        <source>Browse…</source>
        <translation>ब्राउज़ करें…</translation>
    </message>
    <message>
        <source>CA Bundle</source>
        <translation>CA बंडल</translation>
    </message>
    <message>
        <source>Certificates (*.pem *.crt);;All files (*)</source>
        <translation>प्रमाणपत्र (*.pem *.crt);;सभी फ़ाइलें (*)</translation>
    </message>
    <message>
        <source>CA bundle:</source>
        <translation>CA बंडल:</translation>
    </message>
    <message>
        <source>When supported (AWS default)</source>
        <translation>जब समर्थित हो (AWS डिफ़ॉल्ट)</translation>
    </message>
    <message>
        <source>Only when required (most compatible)</source>
        <translation>केवल आवश्यक होने पर (सबसे अधिक संगत)</translation>
    </message>
    <message>
        <source>Some S3-compatible services reject the newer integrity checksum headers.</source>
        <translation>कुछ S3-संगत सेवाएँ नए इंटीग्रिटी चेकसम हेडर अस्वीकार करती हैं।</translation>
    </message>
    <message>
        <source>Request checksums:</source>
        <translation>अनुरोध चेकसम:</translation>
    </message>
    <message>
        <source>Bucket default</source>
        <translation>बकेट डिफ़ॉल्ट</translation>
    </message>
    <message>
        <source>Upload storage class:</source>
        <translation>अपलोड स्टोरेज क्लास:</translation>
    </message>
    <message>
        <source>bucket-a, bucket-b</source>
        <translation>bucket-a, bucket-b</translation>
    </message>
    <message>
        <source>Buckets to show even when the credentials may not list buckets.</source>
        <translation>वे बकेट जिन्हें तब भी दिखाना है जब क्रेडेंशियल बकेट सूचीबद्ध न कर पाएँ।</translation>
    </message>
    <message>
        <source>Pinned buckets:</source>
        <translation>पिन किए गए बकेट:</translation>
    </message>
    <message>
        <source>bucket-a, bucket-b, or * for all</source>
        <translation>bucket-a, bucket-b, या सभी के लिए *</translation>
    </message>
    <message>
        <source>Requester Pays buckets: requests to them are billed to your account (x-amz-request-payer).</source>
        <translation>अनुरोधकर्ता भुगतान करता है वाले बकेट: उनके अनुरोधों का बिल आपके खाते में जाता है (x-amz-request-payer)।</translation>
    </message>
    <message>
        <source>Requester pays:</source>
        <translation>अनुरोधकर्ता भुगतान करता है:</translation>
    </message>
    <message>
        <source> s</source>
        <translation> सेकंड</translation>
    </message>
    <message>
        <source>Request timeout:</source>
        <translation>अनुरोध टाइमआउट:</translation>
    </message>
    <message>
        <source>&amp;Test Connection</source>
        <translation>कनेक्शन जाँचें(&amp;T)</translation>
    </message>
    <message>
        <source>&amp;Open</source>
        <translation>खोलें(&amp;O)</translation>
    </message>
    <message>
        <source>Stored in keychain — leave empty to keep</source>
        <translation>कीचेन में संग्रहीत — बनाए रखने के लिए खाली छोड़ें</translation>
    </message>
    <message>
        <source>New %1 connection</source>
        <translation>नया %1 कनेक्शन</translation>
    </message>
    <message>
        <source>%1 (copy)</source>
        <translation>%1 (प्रतिलिपि)</translation>
    </message>
    <message>
        <source>Delete Connection</source>
        <translation>कनेक्शन हटाएँ</translation>
    </message>
    <message>
        <source>Delete the connection &quot;%1&quot; and its stored secret?</source>
        <translation>कनेक्शन &quot;%1&quot; और उसका संग्रहीत सीक्रेट हटाएँ?</translation>
    </message>
    <message>
        <source>AWS: %1</source>
        <translation>AWS: %1</translation>
    </message>
    <message>
        <source>Import AWS Profiles</source>
        <translation>AWS प्रोफ़ाइल आयात करें</translation>
    </message>
    <message>
        <source>No profiles found in %1.</source>
        <translation>%1 में कोई प्रोफ़ाइल नहीं मिली।</translation>
    </message>
    <message>
        <source>All AWS profiles are already imported.</source>
        <translation>सभी AWS प्रोफ़ाइल पहले ही आयात की जा चुकी हैं।</translation>
    </message>
    <message>
        <source>Uses AWS_ACCESS_KEY_ID, AWS_SECRET_ACCESS_KEY and AWS_SESSION_TOKEN from the environment the application was started with.</source>
        <translation>एप्लिकेशन जिस एनवायरनमेंट के साथ शुरू हुआ था, उससे AWS_ACCESS_KEY_ID, AWS_SECRET_ACCESS_KEY और AWS_SESSION_TOKEN का उपयोग करता है।</translation>
    </message>
    <message>
        <source>Tries environment variables, the default profile, SSO, web identity and container/instance credentials, in the AWS SDK&apos;s standard order.</source>
        <translation>AWS SDK के मानक क्रम में एनवायरनमेंट वेरिएबल, डिफ़ॉल्ट प्रोफ़ाइल, SSO, वेब आइडेंटिटी और कंटेनर/इंस्टेंस क्रेडेंशियल आज़माता है।</translation>
    </message>
    <message>
        <source>Requests are not signed. Only public buckets and objects are accessible.</source>
        <translation>अनुरोध साइन नहीं किए जाते। केवल सार्वजनिक बकेट और ऑब्जेक्ट ही एक्सेस किए जा सकते हैं।</translation>
    </message>
    <message>
        <source>Save Connection</source>
        <translation>कनेक्शन सहेजें</translation>
    </message>
    <message>
        <source>A connection with the ID &quot;%1&quot; already exists.</source>
        <translation>ID &quot;%1&quot; वाला कनेक्शन पहले से मौजूद है।</translation>
    </message>
    <message>
        <source>Enter the secret access key.</source>
        <translation>सीक्रेट एक्सेस कुंजी दर्ज करें।</translation>
    </message>
    <message>
        <source>Testing…</source>
        <translation>जाँच हो रही है…</translation>
    </message>
    <message>
        <source>Unsaved Changes</source>
        <translation>असहेजे परिवर्तन</translation>
    </message>
    <message>
        <source>Save the changes to &quot;%1&quot;?</source>
        <translation>&quot;%1&quot; में किए गए परिवर्तन सहेजें?</translation>
    </message>
    <message>
        <source>Connections *</source>
        <translation>कनेक्शन *</translation>
    </message>
</context>
<context>
    <name>s3fm::ConnectionProfile</name>
    <message>
        <source>Amazon S3</source>
        <translation>Amazon S3</translation>
    </message>
    <message>
        <source>MinIO</source>
        <translation>MinIO</translation>
    </message>
    <message>
        <source>Cloudflare R2</source>
        <translation>Cloudflare R2</translation>
    </message>
    <message>
        <source>Wasabi</source>
        <translation>Wasabi</translation>
    </message>
    <message>
        <source>Backblaze B2</source>
        <translation>Backblaze B2</translation>
    </message>
    <message>
        <source>DigitalOcean Spaces</source>
        <translation>DigitalOcean Spaces</translation>
    </message>
    <message>
        <source>Other S3-compatible</source>
        <translation>अन्य S3-संगत</translation>
    </message>
    <message>
        <source>Enter a name for the connection.</source>
        <translation>कनेक्शन के लिए नाम दर्ज करें।</translation>
    </message>
    <message>
        <source>The ID may only contain lowercase letters, digits, &apos;.&apos;, &apos;-&apos; and &apos;_&apos;.</source>
        <translation>ID में केवल छोटे अक्षर, अंक, &apos;.&apos;, &apos;-&apos; और &apos;_&apos; हो सकते हैं।</translation>
    </message>
    <message>
        <source>The endpoint must be an http:// or https:// URL.</source>
        <translation>एंडपॉइंट एक http:// या https:// URL होना चाहिए।</translation>
    </message>
    <message>
        <source>Replace the placeholder in the endpoint URL.</source>
        <translation>एंडपॉइंट URL में प्लेसहोल्डर बदलें।</translation>
    </message>
    <message>
        <source>Do not put a user name or password in the endpoint URL; enter the keys under Credentials.</source>
        <translation>एंडपॉइंट URL में उपयोगकर्ता नाम या पासवर्ड न डालें; कुंजियाँ क्रेडेंशियल में दर्ज करें।</translation>
    </message>
    <message>
        <source>Enter the endpoint URL of the S3-compatible service.</source>
        <translation>S3-संगत सेवा का एंडपॉइंट URL दर्ज करें।</translation>
    </message>
    <message>
        <source>Enter a region (for example us-east-1).</source>
        <translation>क्षेत्र दर्ज करें (उदाहरण के लिए us-east-1)।</translation>
    </message>
    <message>
        <source>Enter the access key ID.</source>
        <translation>एक्सेस कुंजी ID दर्ज करें।</translation>
    </message>
    <message>
        <source>Choose an AWS profile.</source>
        <translation>कोई AWS प्रोफ़ाइल चुनें।</translation>
    </message>
    <message>
        <source>The endpoint uses http://: file contents and names travel unencrypted.</source>
        <translation>एंडपॉइंट http:// का उपयोग करता है: फ़ाइलों की सामग्री और नाम बिना एन्क्रिप्शन के भेजे जाते हैं।</translation>
    </message>
    <message>
        <source>TLS certificates are not verified: another server could pose as this one.</source>
        <translation>TLS प्रमाणपत्र सत्यापित नहीं किए जाते: कोई दूसरा सर्वर इसका रूप धारण कर सकता है।</translation>
    </message>
</context>
<context>
    <name>s3fm::ConnectionStore</name>
    <message>
        <source>Could not write the settings file</source>
        <translation>सेटिंग्स फ़ाइल नहीं लिखी जा सकी</translation>
    </message>
</context>
<context>
    <name>s3fm::ContentCompare</name>
    <message>
        <source>Error reading %1</source>
        <translation>%1 पढ़ने में त्रुटि</translation>
    </message>
    <message>
        <source>The object has no checksum to compare with (encrypted with SSE-KMS or SSE-C, and no stored checksum).</source>
        <translation>ऑब्जेक्ट के पास तुलना के लिए कोई चेकसम नहीं है (SSE-KMS या SSE-C से एन्क्रिप्टेड, और कोई संग्रहीत चेकसम नहीं)।</translation>
    </message>
    <message>
        <source>The objects were uploaded in different parts or are encrypted with SSE-KMS or SSE-C; their ETags do not tell whether the content is the same.</source>
        <translation>ऑब्जेक्ट अलग-अलग भागों में अपलोड किए गए थे या SSE-KMS या SSE-C से एन्क्रिप्टेड हैं; उनके ETag से पता नहीं चलता कि सामग्री समान है या नहीं।</translation>
    </message>
</context>
<context>
    <name>s3fm::CreateBucketDialog</name>
    <message>
        <source>New Bucket</source>
        <translation>नया बकेट</translation>
    </message>
    <message>
        <source>lowercase letters, digits, dots and hyphens</source>
        <translation>छोटे अक्षर, अंक, बिंदु और हाइफ़न</translation>
    </message>
    <message>
        <source>&amp;Name:</source>
        <translation>नाम(&amp;N):</translation>
    </message>
    <message>
        <source>endpoint default</source>
        <translation>एंडपॉइंट डिफ़ॉल्ट</translation>
    </message>
    <message>
        <source>&amp;Region:</source>
        <translation>क्षेत्र(&amp;R):</translation>
    </message>
    <message>
        <source>Default (bucket owner enforced: ACLs disabled)</source>
        <translation>डिफ़ॉल्ट (बकेट स्वामी लागू: ACL अक्षम)</translation>
    </message>
    <message>
        <source>Bucket owner preferred (ACLs enabled)</source>
        <translation>बकेट स्वामी को प्राथमिकता (ACL सक्षम)</translation>
    </message>
    <message>
        <source>Object writer (ACLs enabled)</source>
        <translation>ऑब्जेक्ट लेखक (ACL सक्षम)</translation>
    </message>
    <message>
        <source>Object &amp;ownership:</source>
        <translation>ऑब्जेक्ट स्वामित्व(&amp;O):</translation>
    </message>
    <message>
        <source>None</source>
        <translation>कोई नहीं</translation>
    </message>
    <message>
        <source>Canned &amp;ACL:</source>
        <translation>कैन्ड ACL(&amp;A):</translation>
    </message>
    <message>
        <source>Enable Object &amp;Lock (turns on versioning; cannot be turned off)</source>
        <translation>ऑब्जेक्ट लॉक सक्षम करें (वर्शनिंग चालू करता है; बंद नहीं किया जा सकता)(&amp;L)</translation>
    </message>
    <message>
        <source>&lt;small&gt;New AWS buckets block public access by default; public ACLs fail until the public access block is relaxed.&lt;/small&gt;</source>
        <translation>&lt;small&gt;नए AWS बकेट डिफ़ॉल्ट रूप से सार्वजनिक एक्सेस ब्लॉक करते हैं; सार्वजनिक एक्सेस ब्लॉक में ढील दिए जाने तक सार्वजनिक ACL विफल होते हैं।&lt;/small&gt;</translation>
    </message>
    <message>
        <source>Create</source>
        <translation>बनाएँ</translation>
    </message>
    <message>
        <source>Enter a bucket name.</source>
        <translation>बकेट का नाम दर्ज करें।</translation>
    </message>
</context>
<context>
    <name>s3fm::DeleteBucketDialog</name>
    <message>
        <source>Delete Bucket</source>
        <translation>बकेट हटाएँ</translation>
    </message>
    <message>
        <source>Permanently delete the empty bucket &lt;b&gt;%1&lt;/b&gt;?</source>
        <translation>खाली बकेट &lt;b&gt;%1&lt;/b&gt; को स्थायी रूप से हटाएँ?</translation>
    </message>
    <message>
        <source>objects</source>
        <translation>ऑब्जेक्ट</translation>
    </message>
    <message>
        <source>object versions or delete markers</source>
        <translation>ऑब्जेक्ट संस्करण या डिलीट मार्कर</translation>
    </message>
    <message>
        <source>incomplete multipart uploads</source>
        <translation>अधूरे मल्टीपार्ट अपलोड</translation>
    </message>
    <message>
        <source>&lt;b&gt;%1&lt;/b&gt; is not empty: it contains %2.&lt;br&gt;&lt;br&gt;To delete it, every object, every version and every incomplete upload is deleted first. &lt;b&gt;This cannot be undone.&lt;/b&gt;</source>
        <translation>&lt;b&gt;%1&lt;/b&gt; खाली नहीं है: इसमें %2 हैं।&lt;br&gt;&lt;br&gt;इसे हटाने के लिए, पहले हर ऑब्जेक्ट, हर संस्करण और हर अधूरा अपलोड हटाया जाता है। &lt;b&gt;इसे पूर्ववत नहीं किया जा सकता।&lt;/b&gt;</translation>
    </message>
    <message>
        <source>&amp;Empty the bucket, then delete it</source>
        <translation>बकेट खाली करें, फिर उसे हटाएँ(&amp;E)</translation>
    </message>
    <message>
        <source>&amp;Bypass governance-mode retention (needs s3:BypassGovernanceRetention)</source>
        <translation>गवर्नेंस-मोड रिटेंशन को बायपास करें (s3:BypassGovernanceRetention आवश्यक)(&amp;B)</translation>
    </message>
    <message>
        <source>Type the bucket name to confirm:</source>
        <translation>पुष्टि के लिए बकेट का नाम टाइप करें:</translation>
    </message>
    <message>
        <source>Delete</source>
        <translation>हटाएँ</translation>
    </message>
    <message>
        <source>Empty and Delete</source>
        <translation>खाली करें और हटाएँ</translation>
    </message>
</context>
<context>
    <name>s3fm::EncryptionPicker</name>
    <message>
        <source>Unchanged / bucket default</source>
        <translation>अपरिवर्तित / बकेट डिफ़ॉल्ट</translation>
    </message>
    <message>
        <source>KMS key id, ARN or alias (empty: aws/s3)</source>
        <translation>KMS कुंजी id, ARN या उपनाम (खाली: aws/s3)</translation>
    </message>
</context>
<context>
    <name>s3fm::EntryListModel</name>
    <message>
        <source>Press Space to calculate the folder size</source>
        <translation>फ़ोल्डर का आकार गिनने के लिए Space दबाएँ</translation>
    </message>
    <message>
        <source>Waiting to calculate the folder size</source>
        <translation>फ़ोल्डर का आकार गिनने की प्रतीक्षा</translation>
    </message>
    <message>
        <source>Counting… %1 so far (%2)</source>
        <translation>गिनती जारी… अब तक %1 (%2)</translation>
    </message>
    <message numerus="yes">
        <source>%n file(s)</source>
        <translation>
            <numerusform>%n फ़ाइल</numerusform>
            <numerusform>%n फ़ाइलें</numerusform>
        </translation>
    </message>
    <message>
        <source>%1 (%2 bytes)
%3, %4</source>
        <comment>folder size: size, bytes, files, subfolders</comment>
        <translation>%1 (%2 बाइट)
%3, %4</translation>
    </message>
    <message numerus="yes">
        <source>%n subfolder(s)</source>
        <translation>
            <numerusform>%n सबफ़ोल्डर</numerusform>
            <numerusform>%n सबफ़ोल्डर</numerusform>
        </translation>
    </message>
    <message>
        <source>Cannot calculate the folder size: %1</source>
        <translation>फ़ोल्डर का आकार नहीं गिना जा सका: %1</translation>
    </message>
    <message>
        <source>No provider for %1</source>
        <translation>%1 के लिए कोई प्रदाता नहीं</translation>
    </message>
    <message>
        <source>Bucket</source>
        <translation>बकेट</translation>
    </message>
    <message>
        <source>Connection</source>
        <translation>कनेक्शन</translation>
    </message>
    <message>
        <source>Folder</source>
        <translation>फ़ोल्डर</translation>
    </message>
    <message>
        <source>File</source>
        <translation>फ़ाइल</translation>
    </message>
    <message>
        <source>%1 file</source>
        <translation>%1 फ़ाइल</translation>
    </message>
    <message>
        <source>&lt;UP&gt;</source>
        <translation>&lt;UP&gt;</translation>
    </message>
    <message>
        <source>%1…</source>
        <comment>folder size while counting</comment>
        <translation>%1…</translation>
    </message>
    <message>
        <source>&lt;ERROR&gt;</source>
        <comment>folder size could not be calculated</comment>
        <translation>&lt;ERROR&gt;</translation>
    </message>
    <message>
        <source>&lt;DIR&gt;</source>
        <translation>&lt;DIR&gt;</translation>
    </message>
    <message>
        <source>Delete marker (deleted)</source>
        <translation>डिलीट मार्कर (हटाया गया)</translation>
    </message>
    <message>
        <source>Delete marker</source>
        <translation>डिलीट मार्कर</translation>
    </message>
    <message>
        <source>%1 (current)</source>
        <translation>%1 (वर्तमान)</translation>
    </message>
    <message>
        <source>%1
→ %2</source>
        <translation>%1
→ %2</translation>
    </message>
    <message>
        <source>Name</source>
        <translation>नाम</translation>
    </message>
    <message>
        <source>Size</source>
        <translation>आकार</translation>
    </message>
    <message>
        <source>Modified</source>
        <translation>संशोधित</translation>
    </message>
    <message>
        <source>Type</source>
        <translation>प्रकार</translation>
    </message>
    <message>
        <source>Storage class</source>
        <translation>स्टोरेज क्लास</translation>
    </message>
    <message>
        <source>ETag</source>
        <translation>ETag</translation>
    </message>
    <message>
        <source>Version</source>
        <translation>संस्करण</translation>
    </message>
    <message>
        <source>Comparison</source>
        <translation>तुलना</translation>
    </message>
</context>
<context>
    <name>s3fm::EntryMimeData</name>
    <message>
        <source>Cannot create a temporary folder</source>
        <translation>अस्थायी फ़ोल्डर नहीं बनाया जा सका</translation>
    </message>
    <message>
        <source>Nothing to download</source>
        <translation>डाउनलोड करने के लिए कुछ नहीं</translation>
    </message>
    <message>
        <source>Downloading for the drop…</source>
        <translation>ड्रॉप के लिए डाउनलोड हो रहा है…</translation>
    </message>
    <message>
        <source>Cancel</source>
        <translation>रद्द करें</translation>
    </message>
    <message>
        <source>Drag and Drop</source>
        <translation>खींचें और छोड़ें</translation>
    </message>
    <message>
        <source>Listing folders to download…</source>
        <translation>डाउनलोड के लिए फ़ोल्डर सूचीबद्ध किए जा रहे हैं…</translation>
    </message>
    <message>
        <source>Downloading for the drop: %1 of %2…</source>
        <translation>ड्रॉप के लिए डाउनलोड हो रहा है: %2 में से %1…</translation>
    </message>
</context>
<context>
    <name>s3fm::Error</name>
    <message>
        <source>Operation cancelled</source>
        <translation>कार्रवाई रद्द की गई</translation>
    </message>
    <message>
        <source>Error: %1</source>
        <translation>त्रुटि: %1</translation>
    </message>
    <message>
        <source>Details: %1</source>
        <translation>विवरण: %1</translation>
    </message>
    <message>
        <source>Request ID: %1</source>
        <translation>अनुरोध ID: %1</translation>
    </message>
    <message>
        <source>Extended request ID: %1</source>
        <translation>विस्तारित अनुरोध ID: %1</translation>
    </message>
    <message>
        <source>It may have been moved or deleted. Refresh the panel (Ctrl+R) and try again.</source>
        <translation>हो सकता है यह स्थानांतरित या हटा दिया गया हो। पैनल रीफ़्रेश करें (Ctrl+R) और फिर से प्रयास करें।</translation>
    </message>
    <message>
        <source>Check the permissions of the file or folder, or of the connection&apos;s credentials.</source>
        <translation>फ़ाइल या फ़ोल्डर की अनुमतियाँ, या कनेक्शन के क्रेडेंशियल जाँचें।</translation>
    </message>
    <message>
        <source>Choose another name, or delete or rename the existing item first.</source>
        <translation>कोई दूसरा नाम चुनें, या पहले मौजूदा आइटम को हटाएँ या उसका नाम बदलें।</translation>
    </message>
    <message>
        <source>Delete or move its contents first.</source>
        <translation>पहले इसकी सामग्री हटाएँ या स्थानांतरित करें।</translation>
    </message>
    <message>
        <source>Check the network connection, the endpoint address of the connection and any proxy, then try again.</source>
        <translation>नेटवर्क कनेक्शन, कनेक्शन का एंडपॉइंट पता और प्रॉक्सी (यदि हो) जाँचें, फिर से प्रयास करें।</translation>
    </message>
    <message>
        <source>The network or the server is slow. Try again; for large files lower the number of parallel transfers in Transfers &gt; Transfer Settings.</source>
        <translation>नेटवर्क या सर्वर धीमा है। फिर से प्रयास करें; बड़ी फ़ाइलों के लिए ट्रांसफ़र &gt; ट्रांसफ़र सेटिंग्स में समानांतर ट्रांसफ़र की संख्या घटाएँ।</translation>
    </message>
    <message>
        <source>Check that the disk is available, not full and writable.</source>
        <translation>जाँचें कि डिस्क उपलब्ध है, भरी नहीं है और उस पर लिखा जा सकता है।</translation>
    </message>
    <message>
        <source>Check the credentials in Connections &gt; Manage Connections.</source>
        <translation>कनेक्शन &gt; कनेक्शन प्रबंधित करें में क्रेडेंशियल जाँचें।</translation>
    </message>
    <message>
        <source>Wait a moment and try again, or lower the number of parallel transfers in Transfers &gt; Transfer Settings.</source>
        <translation>थोड़ी देर रुककर फिर से प्रयास करें, या ट्रांसफ़र &gt; ट्रांसफ़र सेटिंग्स में समानांतर ट्रांसफ़र की संख्या घटाएँ।</translation>
    </message>
</context>
<context>
    <name>s3fm::ErrorMessage</name>
    <message>
        <source>&amp;Copy Details</source>
        <translation>विवरण कॉपी करें(&amp;C)</translation>
    </message>
    <message>
        <source>Copied</source>
        <translation>कॉपी किया गया</translation>
    </message>
</context>
<context>
    <name>s3fm::Format</name>
    <message>
        <source>%1 B</source>
        <comment>size in bytes</comment>
        <translation>%1 बाइट</translation>
    </message>
    <message>
        <source>%1/s</source>
        <comment>transfer rate</comment>
        <translation>%1/से.</translation>
    </message>
</context>
<context>
    <name>s3fm::KeyValueEditor</name>
    <message>
        <source>Add</source>
        <translation>जोड़ें</translation>
    </message>
    <message>
        <source>Remove</source>
        <translation>हटाएँ</translation>
    </message>
</context>
<context>
    <name>s3fm::LifecycleRuleDialog</name>
    <message>
        <source> days</source>
        <translation> दिन</translation>
    </message>
    <message>
        <source>bytes (empty: no limit)</source>
        <translation>बाइट (खाली: कोई सीमा नहीं)</translation>
    </message>
    <message>
        <source>Add</source>
        <translation>जोड़ें</translation>
    </message>
    <message>
        <source>Remove</source>
        <translation>हटाएँ</translation>
    </message>
    <message>
        <source>Lifecycle Rule</source>
        <translation>लाइफ़साइकल नियम</translation>
    </message>
    <message>
        <source>optional; S3 generates one</source>
        <translation>वैकल्पिक; S3 एक बना देता है</translation>
    </message>
    <message>
        <source>&amp;Enabled</source>
        <translation>सक्षम(&amp;E)</translation>
    </message>
    <message>
        <source>Rule &amp;ID:</source>
        <translation>नियम ID(&amp;I):</translation>
    </message>
    <message>
        <source>&amp;Filter</source>
        <translation>फ़िल्टर(&amp;F)</translation>
    </message>
    <message>
        <source>&amp;Current Versions</source>
        <translation>वर्तमान संस्करण(&amp;C)</translation>
    </message>
    <message>
        <source>&amp;Noncurrent Versions &amp;&amp; Uploads</source>
        <translation>गैर-वर्तमान संस्करण &amp;&amp; अपलोड(&amp;N)</translation>
    </message>
    <message>
        <source>The rule applies to objects matching every condition below; with no conditions it applies to the whole bucket.</source>
        <translation>नियम नीचे दी गई हर शर्त से मेल खाने वाले ऑब्जेक्ट पर लागू होता है; कोई शर्त न होने पर यह पूरे बकेट पर लागू होता है।</translation>
    </message>
    <message>
        <source>e.g. logs/</source>
        <translation>जैसे logs/</translation>
    </message>
    <message>
        <source>Key &amp;prefix:</source>
        <translation>कुंजी प्रीफ़िक्स(&amp;P):</translation>
    </message>
    <message>
        <source>Larger than:</source>
        <translation>इससे बड़ा:</translation>
    </message>
    <message>
        <source>Smaller than:</source>
        <translation>इससे छोटा:</translation>
    </message>
    <message>
        <source>Tag</source>
        <translation>टैग</translation>
    </message>
    <message>
        <source>Value</source>
        <translation>मान</translation>
    </message>
    <message>
        <source>Object tags:</source>
        <translation>ऑब्जेक्ट टैग:</translation>
    </message>
    <message>
        <source>Move to storage class</source>
        <translation>स्टोरेज क्लास में ले जाएँ</translation>
    </message>
    <message>
        <source>After (days or YYYY-MM-DD)</source>
        <translation>इसके बाद (दिन या YYYY-MM-DD)</translation>
    </message>
    <message>
        <source>Transitions:</source>
        <translation>ट्रांज़िशन:</translation>
    </message>
    <message>
        <source>Never</source>
        <translation>कभी नहीं</translation>
    </message>
    <message>
        <source>After</source>
        <translation>इसके बाद</translation>
    </message>
    <message>
        <source>On date</source>
        <translation>इस तारीख को</translation>
    </message>
    <message>
        <source>Expire (delete) objects:</source>
        <translation>ऑब्जेक्ट की अवधि समाप्त करें (हटाएँ):</translation>
    </message>
    <message>
        <source>Remove expired delete markers (markers without noncurrent versions)</source>
        <translation>समाप्त डिलीट मार्कर हटाएँ (बिना गैर-वर्तमान संस्करणों वाले मार्कर)</translation>
    </message>
    <message>
        <source>&lt;small&gt;In a versioned bucket, expiring a current version adds a delete marker; the data stays as a noncurrent version.&lt;/small&gt;</source>
        <translation>&lt;small&gt;वर्शनिंग वाले बकेट में, वर्तमान संस्करण की अवधि समाप्त होने पर एक डिलीट मार्कर जुड़ता है; डेटा गैर-वर्तमान संस्करण के रूप में बना रहता है।&lt;/small&gt;</translation>
    </message>
    <message>
        <source>Days after becoming noncurrent</source>
        <translation>गैर-वर्तमान होने के बाद के दिन</translation>
    </message>
    <message>
        <source>Keep newest (optional)</source>
        <translation>सबसे नए रखें (वैकल्पिक)</translation>
    </message>
    <message>
        <source>Delete after</source>
        <translation>इसके बाद हटाएँ</translation>
    </message>
    <message>
        <source>keeping the newest</source>
        <translation>सबसे नए रखते हुए</translation>
    </message>
    <message>
        <source>none</source>
        <translation>कोई नहीं</translation>
    </message>
    <message>
        <source>Noncurrent versions:</source>
        <translation>गैर-वर्तमान संस्करण:</translation>
    </message>
    <message>
        <source>Abort incomplete multipart uploads after</source>
        <translation>अधूरे मल्टीपार्ट अपलोड इसके बाद रद्द करें</translation>
    </message>
    <message>
        <source>Uploads:</source>
        <translation>अपलोड:</translation>
    </message>
</context>
<context>
    <name>s3fm::LocalExport</name>
    <message>
        <source>More than %1 to download; copy the items to a local folder instead</source>
        <translation>%1 से अधिक डाउनलोड करना होगा; इसके बजाय आइटम किसी स्थानीय फ़ोल्डर में कॉपी करें</translation>
    </message>
    <message>
        <source>Cannot create %1</source>
        <translation>%1 नहीं बनाया जा सका</translation>
    </message>
</context>
<context>
    <name>s3fm::LocalProvider</name>
    <message>
        <source>No such file or directory: %1</source>
        <translation>ऐसी कोई फ़ाइल या डायरेक्टरी नहीं: %1</translation>
    </message>
    <message>
        <source>permission denied</source>
        <translation>अनुमति अस्वीकृत</translation>
    </message>
    <message>
        <source>Not a local location</source>
        <translation>स्थानीय स्थान नहीं है</translation>
    </message>
    <message>
        <source>Not a directory: %1</source>
        <translation>डायरेक्टरी नहीं है: %1</translation>
    </message>
    <message>
        <source>Permission denied: %1</source>
        <translation>अनुमति अस्वीकृत: %1</translation>
    </message>
    <message>
        <source>Invalid directory</source>
        <translation>अमान्य डायरेक्टरी</translation>
    </message>
    <message>
        <source>Already exists: %1</source>
        <translation>पहले से मौजूद है: %1</translation>
    </message>
    <message>
        <source>Cannot create directory %1</source>
        <translation>डायरेक्टरी %1 नहीं बनाई जा सकी</translation>
    </message>
    <message>
        <source>Refusing to delete a filesystem root</source>
        <translation>फ़ाइल सिस्टम रूट को हटाने से इनकार किया गया</translation>
    </message>
    <message>
        <source>%1: not found</source>
        <translation>%1: नहीं मिला</translation>
    </message>
    <message>
        <source>… and %1 more</source>
        <translation>… और %1 अन्य</translation>
    </message>
    <message numerus="yes">
        <source>%n item(s) could not be deleted</source>
        <translation>
            <numerusform>%n आइटम हटाया नहीं जा सका</numerusform>
            <numerusform>%n आइटम हटाए नहीं जा सके</numerusform>
        </translation>
    </message>
    <message>
        <source>Cannot move %1</source>
        <translation>%1 को ले जाया नहीं जा सका</translation>
    </message>
    <message>
        <source>Cannot move a directory across filesystems directly</source>
        <translation>किसी डायरेक्टरी को सीधे दूसरे फ़ाइल सिस्टम पर नहीं ले जाया जा सकता</translation>
    </message>
    <message>
        <source>Is a directory: %1</source>
        <translation>यह एक डायरेक्टरी है: %1</translation>
    </message>
    <message>
        <source>Cannot read %1</source>
        <translation>%1 पढ़ा नहीं जा सका</translation>
    </message>
    <message>
        <source>Cannot write %1</source>
        <translation>%1 लिखा नहीं जा सका</translation>
    </message>
    <message>
        <source>Error reading %1</source>
        <translation>%1 पढ़ने में त्रुटि</translation>
    </message>
    <message>
        <source>Error writing %1</source>
        <translation>%1 लिखने में त्रुटि</translation>
    </message>
    <message>
        <source>Integrity check failed for %1</source>
        <translation>%1 की इंटीग्रिटी जाँच विफल रही</translation>
    </message>
    <message>
        <source>%1 bytes written, %2 expected</source>
        <translation>%1 बाइट लिखे गए, %2 अपेक्षित थे</translation>
    </message>
    <message>
        <source>Not a file: %1</source>
        <translation>फ़ाइल नहीं है: %1</translation>
    </message>
</context>
<context>
    <name>s3fm::LogBuffer</name>
    <message>
        <source>Debug</source>
        <translation>डीबग</translation>
    </message>
    <message>
        <source>Info</source>
        <translation>जानकारी</translation>
    </message>
    <message>
        <source>Warning</source>
        <translation>चेतावनी</translation>
    </message>
    <message>
        <source>Error</source>
        <translation>त्रुटि</translation>
    </message>
    <message>
        <source>Fatal</source>
        <translation>घातक</translation>
    </message>
</context>
<context>
    <name>s3fm::LogDock</name>
    <message>
        <source>Log</source>
        <translation>लॉग</translation>
    </message>
    <message>
        <source>Lowest level shown</source>
        <translation>दिखाया जाने वाला न्यूनतम स्तर</translation>
    </message>
    <message>
        <source>All levels</source>
        <translation>सभी स्तर</translation>
    </message>
    <message>
        <source>Info and above</source>
        <translation>जानकारी और ऊपर</translation>
    </message>
    <message>
        <source>Warnings and errors</source>
        <translation>चेतावनियाँ और त्रुटियाँ</translation>
    </message>
    <message>
        <source>Errors only</source>
        <translation>केवल त्रुटियाँ</translation>
    </message>
    <message>
        <source>Category</source>
        <translation>श्रेणी</translation>
    </message>
    <message>
        <source>All categories</source>
        <translation>सभी श्रेणियाँ</translation>
    </message>
    <message>
        <source>Filter messages</source>
        <translation>संदेश फ़िल्टर करें</translation>
    </message>
    <message>
        <source>Copy</source>
        <translation>कॉपी करें</translation>
    </message>
    <message>
        <source>Copy the selected messages, or all shown ones</source>
        <translation>चुने गए संदेश कॉपी करें, या सभी दिखाए गए</translation>
    </message>
    <message>
        <source>Save…</source>
        <translation>सहेजें…</translation>
    </message>
    <message>
        <source>Save the shown messages to a file</source>
        <translation>दिखाए गए संदेश फ़ाइल में सहेजें</translation>
    </message>
    <message>
        <source>Clear</source>
        <translation>साफ़ करें</translation>
    </message>
    <message>
        <source>Remove all messages</source>
        <translation>सभी संदेश हटाएँ</translation>
    </message>
    <message>
        <source>Log messages</source>
        <translation>लॉग संदेश</translation>
    </message>
    <message>
        <source>Save Log</source>
        <translation>लॉग सहेजें</translation>
    </message>
    <message>
        <source>Log files (*.log *.txt)</source>
        <translation>लॉग फ़ाइलें (*.log *.txt)</translation>
    </message>
    <message>
        <source>Could not write %1</source>
        <translation>%1 में लिखा नहीं जा सका</translation>
    </message>
</context>
<context>
    <name>s3fm::LogModel</name>
    <message>
        <source>Time</source>
        <translation>समय</translation>
    </message>
    <message>
        <source>Level</source>
        <translation>स्तर</translation>
    </message>
    <message>
        <source>Category</source>
        <translation>श्रेणी</translation>
    </message>
    <message>
        <source>Message</source>
        <translation>संदेश</translation>
    </message>
</context>
<context>
    <name>s3fm::MainWindow</name>
    <message>
        <source>S3 File Manager</source>
        <translation>S3 फ़ाइल मैनेजर</translation>
    </message>
    <message>
        <source>Drag and Drop</source>
        <translation>खींचें और छोड़ें</translation>
    </message>
    <message>
        <source>The items could not be dropped: %1</source>
        <translation>आइटम छोड़े नहीं जा सके: %1</translation>
    </message>
    <message>
        <source>Uploaded %1</source>
        <translation>%1 अपलोड किया गया</translation>
    </message>
    <message>
        <source>&amp;Edit</source>
        <translation>संपादन(&amp;E)</translation>
    </message>
    <message>
        <source>&amp;Copy…</source>
        <translation>कॉपी करें(&amp;C)…</translation>
    </message>
    <message>
        <source>&amp;Move…</source>
        <translation>ले जाएँ(&amp;M)…</translation>
    </message>
    <message>
        <source>&amp;Rename…</source>
        <translation>नाम बदलें(&amp;R)…</translation>
    </message>
    <message>
        <source>New &amp;Folder…</source>
        <translation>नया फ़ोल्डर(&amp;F)…</translation>
    </message>
    <message>
        <source>&amp;Delete…</source>
        <translation>हटाएँ(&amp;D)…</translation>
    </message>
    <message>
        <source>Settin&amp;gs…</source>
        <translation>सेटिंग्स(&amp;G)…</translation>
    </message>
    <message>
        <source>&amp;Quit</source>
        <translation>बाहर निकलें(&amp;Q)</translation>
    </message>
    <message>
        <source>Copy &amp;Location</source>
        <translation>स्थान कॉपी करें(&amp;L)</translation>
    </message>
    <message>
        <source>Copy S3 &amp;URI</source>
        <translation>S3 URI कॉपी करें(&amp;U)</translation>
    </message>
    <message>
        <source>Copy &amp;HTTP URL</source>
        <translation>HTTP URL कॉपी करें(&amp;H)</translation>
    </message>
    <message>
        <source>Copy &amp;ARN</source>
        <translation>ARN कॉपी करें(&amp;A)</translation>
    </message>
    <message>
        <source>&amp;Properties</source>
        <translation>गुण(&amp;P)</translation>
    </message>
    <message>
        <source>&amp;Share Link (Presigned URL)…</source>
        <translation>लिंक साझा करें (प्रीसाइन्ड URL)(&amp;S)…</translation>
    </message>
    <message>
        <source>Show &amp;Versions</source>
        <translation>संस्करण दिखाएँ(&amp;V)</translation>
    </message>
    <message>
        <source>Browse &amp;As Of…</source>
        <translation>किसी समय के अनुसार ब्राउज़ करें(&amp;A)…</translation>
    </message>
    <message>
        <source>Version &amp;History…</source>
        <translation>संस्करण इतिहास(&amp;H)…</translation>
    </message>
    <message>
        <source>&amp;Restore from Archive…</source>
        <translation>आर्काइव से पुनर्स्थापित करें(&amp;R)…</translation>
    </message>
    <message>
        <source>&amp;Incomplete Multipart Uploads…</source>
        <translation>अधूरे मल्टीपार्ट अपलोड(&amp;I)…</translation>
    </message>
    <message>
        <source>New &amp;Bucket…</source>
        <translation>नया बकेट(&amp;B)…</translation>
    </message>
    <message>
        <source>B&amp;ucket Properties…</source>
        <translation>बकेट गुण(&amp;U)…</translation>
    </message>
    <message>
        <source>Select &amp;All</source>
        <translation>सभी चुनें(&amp;A)</translation>
    </message>
    <message>
        <source>&amp;Deselect All</source>
        <translation>सभी का चयन हटाएँ(&amp;D)</translation>
    </message>
    <message>
        <source>&amp;Invert Selection</source>
        <translation>चयन उलटें(&amp;I)</translation>
    </message>
    <message>
        <source>Quick &amp;Filter…</source>
        <translation>त्वरित फ़िल्टर(&amp;F)…</translation>
    </message>
    <message>
        <source>F&amp;ind Files…</source>
        <translation>फ़ाइलें खोजें(&amp;I)…</translation>
    </message>
    <message>
        <source>&amp;Compare Panels…</source>
        <translation>पैनलों की तुलना करें(&amp;C)…</translation>
    </message>
    <message>
        <source>S&amp;ynchronize Folders…</source>
        <translation>फ़ोल्डर सिंक करें(&amp;Y)…</translation>
    </message>
    <message>
        <source>Go to &amp;Containing Folder</source>
        <translation>संबंधित फ़ोल्डर पर जाएँ(&amp;C)</translation>
    </message>
    <message>
        <source>&amp;Refresh</source>
        <translation>रीफ़्रेश करें(&amp;R)</translation>
    </message>
    <message>
        <source>Calculate Folder Si&amp;zes</source>
        <translation>फ़ोल्डरों का आकार गिनें(&amp;Z)</translation>
    </message>
    <message>
        <source>Show &amp;Hidden Files</source>
        <translation>छिपी फ़ाइलें दिखाएँ(&amp;H)</translation>
    </message>
    <message>
        <source>Function &amp;Key Bar</source>
        <translation>फ़ंक्शन कुंजी बार(&amp;K)</translation>
    </message>
    <message>
        <source>&amp;Swap Panels</source>
        <translation>पैनल अदला-बदली करें(&amp;S)</translation>
    </message>
    <message>
        <source>Open in &amp;Other Panel</source>
        <translation>दूसरे पैनल में खोलें(&amp;O)</translation>
    </message>
    <message>
        <source>Next Pa&amp;ne</source>
        <translation>अगला पैन(&amp;N)</translation>
    </message>
    <message>
        <source>Previous Pan&amp;e</source>
        <translation>पिछला पैन(&amp;E)</translation>
    </message>
    <message>
        <source>&amp;Back</source>
        <translation>पीछे(&amp;B)</translation>
    </message>
    <message>
        <source>&amp;Forward</source>
        <translation>आगे(&amp;F)</translation>
    </message>
    <message>
        <source>&amp;Home</source>
        <translation>होम(&amp;H)</translation>
    </message>
    <message>
        <source>&amp;Root</source>
        <translation>रूट(&amp;R)</translation>
    </message>
    <message>
        <source>Edit &amp;Address</source>
        <translation>पता संपादित करें(&amp;A)</translation>
    </message>
    <message>
        <source>&amp;Left Panel Places…</source>
        <translation>बाएँ पैनल के स्थान(&amp;L)…</translation>
    </message>
    <message>
        <source>R&amp;ight Panel Places…</source>
        <translation>दाएँ पैनल के स्थान(&amp;I)…</translation>
    </message>
    <message>
        <source>&amp;Manage Connections…</source>
        <translation>कनेक्शन प्रबंधित करें(&amp;M)…</translation>
    </message>
    <message>
        <source>Show &amp;Transfers</source>
        <translation>ट्रांसफ़र दिखाएँ(&amp;T)</translation>
    </message>
    <message>
        <source>&amp;Quick View</source>
        <translation>त्वरित दृश्य(&amp;Q)</translation>
    </message>
    <message>
        <source>&amp;Log</source>
        <translation>लॉग(&amp;L)</translation>
    </message>
    <message>
        <source>&amp;Pause All</source>
        <translation>सभी रोकें(&amp;P)</translation>
    </message>
    <message>
        <source>&amp;Resume All</source>
        <translation>सभी फिर से शुरू करें(&amp;R)</translation>
    </message>
    <message>
        <source>&amp;Clear Finished</source>
        <translation>पूर्ण हटाएँ(&amp;C)</translation>
    </message>
    <message>
        <source>Transfer &amp;Settings…</source>
        <translation>ट्रांसफ़र सेटिंग्स(&amp;S)…</translation>
    </message>
    <message>
        <source>Check for &amp;Updates…</source>
        <translation>अपडेट जाँचें(&amp;U)…</translation>
    </message>
    <message>
        <source>&amp;About</source>
        <translation>परिचय(&amp;A)</translation>
    </message>
    <message>
        <source>&amp;File</source>
        <translation>फ़ाइल(&amp;F)</translation>
    </message>
    <message>
        <source>&amp;Select</source>
        <translation>चयन(&amp;S)</translation>
    </message>
    <message>
        <source>&amp;View</source>
        <comment>menu</comment>
        <translation>दृश्य(&amp;V)</translation>
    </message>
    <message>
        <source>&amp;Go</source>
        <translation>जाएँ(&amp;G)</translation>
    </message>
    <message>
        <source>&amp;Bookmarks</source>
        <translation>बुकमार्क(&amp;B)</translation>
    </message>
    <message>
        <source>&amp;Transfers</source>
        <translation>ट्रांसफ़र(&amp;T)</translation>
    </message>
    <message>
        <source>S&amp;3</source>
        <translation>S3(&amp;3)</translation>
    </message>
    <message>
        <source>&amp;Connections</source>
        <translation>कनेक्शन(&amp;C)</translation>
    </message>
    <message>
        <source>&amp;Help</source>
        <translation>सहायता(&amp;H)</translation>
    </message>
    <message>
        <source>Bookmark</source>
        <translation>बुकमार्क</translation>
    </message>
    <message>
        <source>Connection</source>
        <translation>कनेक्शन</translation>
    </message>
    <message>
        <source>Recent location</source>
        <translation>हाल का स्थान</translation>
    </message>
    <message>
        <source>Left file list</source>
        <translation>बाईं फ़ाइल सूची</translation>
    </message>
    <message>
        <source>Right file list</source>
        <translation>दाईं फ़ाइल सूची</translation>
    </message>
    <message>
        <source>The last tab of a panel cannot be closed</source>
        <translation>पैनल का अंतिम टैब बंद नहीं किया जा सकता</translation>
    </message>
    <message>
        <source>Opened %1 in a new tab</source>
        <translation>%1 नए टैब में खोला गया</translation>
    </message>
    <message>
        <source>No recent locations</source>
        <translation>कोई हाल का स्थान नहीं</translation>
    </message>
    <message>
        <source>Clear Recent Locations</source>
        <translation>हाल के स्थान साफ़ करें</translation>
    </message>
    <message>
        <source>%1 is bookmarked already as &quot;%2&quot;</source>
        <translation>%1 पहले से &quot;%2&quot; नाम से बुकमार्क है</translation>
    </message>
    <message>
        <source>Add Bookmark</source>
        <translation>बुकमार्क जोड़ें</translation>
    </message>
    <message>
        <source>Bookmark %1 as:</source>
        <translation>%1 को इस नाम से बुकमार्क करें:</translation>
    </message>
    <message>
        <source>Bookmarked %1</source>
        <translation>%1 बुकमार्क किया गया</translation>
    </message>
    <message>
        <source>Home</source>
        <translation>होम</translation>
    </message>
    <message>
        <source>Root (/)</source>
        <translation>रूट (/)</translation>
    </message>
    <message>
        <source>S3 Connections</source>
        <translation>S3 कनेक्शन</translation>
    </message>
    <message>
        <source>All Connections</source>
        <translation>सभी कनेक्शन</translation>
    </message>
    <message>
        <source>Bookmarks</source>
        <translation>बुकमार्क</translation>
    </message>
    <message>
        <source>Recent Locations</source>
        <translation>हाल के स्थान</translation>
    </message>
    <message>
        <source>Same as Other Panel</source>
        <translation>दूसरे पैनल के समान</translation>
    </message>
    <message>
        <source>Find Files</source>
        <translation>फ़ाइलें खोजें</translation>
    </message>
    <message>
        <source>Open a bucket to search in it.</source>
        <translation>इसमें खोजने के लिए कोई बकेट खोलें।</translation>
    </message>
    <message>
        <source>Open a drive to search in it.</source>
        <translation>इसमें खोजने के लिए कोई ड्राइव खोलें।</translation>
    </message>
    <message>
        <source>Compare Panels</source>
        <translation>पैनलों की तुलना</translation>
    </message>
    <message>
        <source>Both panels need to show a folder.</source>
        <translation>दोनों पैनलों में एक फ़ोल्डर दिखना चाहिए।</translation>
    </message>
    <message>
        <source>Leave the versions view to compare the panels.</source>
        <translation>पैनलों की तुलना करने के लिए संस्करण दृश्य से बाहर निकलें।</translation>
    </message>
    <message>
        <source>Both panels show the same folder.</source>
        <translation>दोनों पैनल एक ही फ़ोल्डर दिखा रहे हैं।</translation>
    </message>
    <message>
        <source>Comparing contents…</source>
        <translation>सामग्री की तुलना हो रही है…</translation>
    </message>
    <message>
        <source>Comparison cancelled</source>
        <translation>तुलना रद्द की गई</translation>
    </message>
    <message>
        <source>A panel changed during the comparison; compare again.</source>
        <translation>तुलना के दौरान एक पैनल बदल गया; फिर से तुलना करें।</translation>
    </message>
    <message numerus="yes">
        <source>%n content check(s) failed; see the tooltips in the comparison column.</source>
        <translation>
            <numerusform>%n सामग्री जाँच विफल रही; तुलना कॉलम में टूलटिप देखें।</numerusform>
            <numerusform>%n सामग्री जाँचें विफल रहीं; तुलना कॉलम में टूलटिप देखें।</numerusform>
        </translation>
    </message>
    <message>
        <source>Only the items loaded so far were compared (scroll down to load more).</source>
        <translation>केवल अब तक लोड किए गए आइटमों की तुलना की गई (और लोड करने के लिए नीचे स्क्रॉल करें)।</translation>
    </message>
    <message>
        <source>Both panels need to show a folder (on S3: a bucket or a folder in it).</source>
        <translation>दोनों पैनलों में एक फ़ोल्डर दिखना चाहिए (S3 पर: एक बकेट या उसके अंदर का फ़ोल्डर)।</translation>
    </message>
    <message>
        <source>Leave the versions view to synchronize the panels.</source>
        <translation>पैनलों को सिंक करने के लिए संस्करण दृश्य से बाहर निकलें।</translation>
    </message>
    <message>
        <source>One folder is inside the other.</source>
        <translation>एक फ़ोल्डर दूसरे के अंदर है।</translation>
    </message>
    <message>
        <source>Synchronize Folders</source>
        <translation>फ़ोल्डर सिंक करें</translation>
    </message>
    <message numerus="yes">
        <source>Copied %n location(s) to the clipboard</source>
        <translation>
            <numerusform>%n स्थान क्लिपबोर्ड पर कॉपी किया गया</numerusform>
            <numerusform>%n स्थान क्लिपबोर्ड पर कॉपी किए गए</numerusform>
        </translation>
    </message>
    <message>
        <source>Queued: %1</source>
        <translation>कतार में: %1</translation>
    </message>
    <message numerus="yes">
        <source>Resuming %n interrupted transfer(s)</source>
        <translation>
            <numerusform>%n बाधित ट्रांसफ़र फिर से शुरू किया जा रहा है</numerusform>
            <numerusform>%n बाधित ट्रांसफ़र फिर से शुरू किए जा रहे हैं</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>%n interrupted transfer(s) restored; resume them in the Transfers panel</source>
        <translation>
            <numerusform>%n बाधित ट्रांसफ़र बहाल किया गया; इसे ट्रांसफ़र पैनल में फिर से शुरू करें</numerusform>
            <numerusform>%n बाधित ट्रांसफ़र बहाल किए गए; इन्हें ट्रांसफ़र पैनल में फिर से शुरू करें</numerusform>
        </translation>
    </message>
    <message>
        <source>Done: %1</source>
        <translation>पूर्ण: %1</translation>
    </message>
    <message numerus="yes">
        <source>%1: %n error(s)</source>
        <translation>
            <numerusform>%1: %n त्रुटि</numerusform>
            <numerusform>%1: %n त्रुटियाँ</numerusform>
        </translation>
    </message>
    <message>
        <source>Cancelled: %1</source>
        <translation>रद्द किया गया: %1</translation>
    </message>
    <message>
        <source>Settings</source>
        <translation>सेटिंग्स</translation>
    </message>
    <message>
        <source>The new language is used after restarting S3 File Manager.</source>
        <translation>नई भाषा S3 फ़ाइल मैनेजर को पुनः आरंभ करने के बाद लागू होगी।</translation>
    </message>
    <message>
        <source>Delete markers cannot be copied.</source>
        <translation>डिलीट मार्कर कॉपी नहीं किए जा सकते।</translation>
    </message>
    <message>
        <source>Versions cannot be moved or renamed; copy them, or use Version History.</source>
        <translation>संस्करणों को ले जाया या उनका नाम बदला नहीं जा सकता; उन्हें कॉपी करें, या संस्करण इतिहास का उपयोग करें।</translation>
    </message>
    <message>
        <source>Folders would be copied with their current contents. Leave the &quot;as of&quot; view to copy folders, or select the files.</source>
        <translation>फ़ोल्डर अपनी वर्तमान सामग्री के साथ कॉपी होंगे। फ़ोल्डर कॉपी करने के लिए &quot;किसी समय के अनुसार&quot; दृश्य से बाहर निकलें, या फ़ाइलें चुनें।</translation>
    </message>
    <message>
        <source>Versions View</source>
        <translation>संस्करण दृश्य</translation>
    </message>
    <message numerus="yes">
        <source>%n item(s)</source>
        <translation>
            <numerusform>%n आइटम</numerusform>
            <numerusform>%n आइटम</numerusform>
        </translation>
    </message>
    <message>
        <source>Move %1 to:</source>
        <translation>%1 को यहाँ ले जाएँ:</translation>
    </message>
    <message>
        <source>Copy %1 to:</source>
        <translation>%1 को यहाँ कॉपी करें:</translation>
    </message>
    <message>
        <source>S3 has no rename: objects are copied, then the originals are deleted.</source>
        <translation>S3 में नाम बदलने की सुविधा नहीं है: ऑब्जेक्ट कॉपी किए जाते हैं, फिर मूल हटा दिए जाते हैं।</translation>
    </message>
    <message>
        <source>Move</source>
        <translation>ले जाएँ</translation>
    </message>
    <message>
        <source>Copy</source>
        <translation>कॉपी करें</translation>
    </message>
    <message>
        <source>Invalid destination: %1</source>
        <translation>अमान्य गंतव्य: %1</translation>
    </message>
    <message>
        <source>Rename</source>
        <translation>नाम बदलें</translation>
    </message>
    <message>
        <source>New name:</source>
        <translation>नया नाम:</translation>
    </message>
    <message>
        <source>The name must not contain path separators.</source>
        <translation>नाम में पाथ विभाजक नहीं होने चाहिए।</translation>
    </message>
    <message>
        <source>Folders cannot be created in search results</source>
        <translation>खोज परिणामों में फ़ोल्डर नहीं बनाए जा सकते</translation>
    </message>
    <message>
        <source>Folders cannot be created here</source>
        <translation>यहाँ फ़ोल्डर नहीं बनाए जा सकते</translation>
    </message>
    <message>
        <source>New Folder</source>
        <translation>नया फ़ोल्डर</translation>
    </message>
    <message>
        <source>Folder name (use / for nested folders):</source>
        <translation>फ़ोल्डर का नाम (नेस्टेड फ़ोल्डरों के लिए / का उपयोग करें):</translation>
    </message>
    <message>
        <source>Invalid folder name: %1</source>
        <translation>अमान्य फ़ोल्डर नाम: %1</translation>
    </message>
    <message>
        <source>Delete</source>
        <translation>हटाएँ</translation>
    </message>
    <message>
        <source>In the versions view only versions can be deleted. Leave it to delete folders.</source>
        <translation>संस्करण दृश्य में केवल संस्करण हटाए जा सकते हैं। फ़ोल्डर हटाने के लिए इससे बाहर निकलें।</translation>
    </message>
    <message>
        <source>Delete Bucket</source>
        <translation>बकेट हटाएँ</translation>
    </message>
    <message>
        <source>Delete buckets one at a time.</source>
        <translation>बकेट एक-एक करके हटाएँ।</translation>
    </message>
    <message>
        <source>These items cannot be deleted here</source>
        <translation>इन आइटम को यहाँ से हटाया नहीं जा सकता</translation>
    </message>
    <message>
        <source>Permanently delete the folder &quot;%1&quot; and everything in it?</source>
        <translation>फ़ोल्डर &quot;%1&quot; और उसमें मौजूद सब कुछ स्थायी रूप से हटाएँ?</translation>
    </message>
    <message>
        <source>Permanently delete &quot;%1&quot;?</source>
        <translation>&quot;%1&quot; को स्थायी रूप से हटाएँ?</translation>
    </message>
    <message numerus="yes">
        <source>Permanently delete %n selected item(s)?</source>
        <translation>
            <numerusform>%n चयनित आइटम को स्थायी रूप से हटाएँ?</numerusform>
            <numerusform>%n चयनित आइटम को स्थायी रूप से हटाएँ?</numerusform>
        </translation>
    </message>
    <message>
        <source>No application to open %1</source>
        <translation>%1 खोलने के लिए कोई एप्लिकेशन नहीं</translation>
    </message>
    <message>
        <source>A delete marker has no content</source>
        <translation>डिलीट मार्कर में कोई सामग्री नहीं होती</translation>
    </message>
    <message>
        <source>Select S3 objects or folders to edit</source>
        <translation>संपादित करने के लिए S3 ऑब्जेक्ट या फ़ोल्डर चुनें</translation>
    </message>
    <message numerus="yes">
        <source>%n selected item(s)</source>
        <translation>
            <numerusform>%n चयनित आइटम</numerusform>
            <numerusform>%n चयनित आइटम</numerusform>
        </translation>
    </message>
    <message>
        <source>Updating objects…</source>
        <translation>ऑब्जेक्ट अपडेट किए जा रहे हैं…</translation>
    </message>
    <message>
        <source>Left / Right</source>
        <translation>Left / Right</translation>
    </message>
    <message>
        <source>Activate the left / right panel</source>
        <translation>बायाँ / दायाँ पैनल सक्रिय करें</translation>
    </message>
    <message>
        <source>Toggle selection (and move down) / toggle selection and calculate the size of a folder</source>
        <translation>चयन टॉगल करें (और नीचे जाएँ) / चयन टॉगल करें और फ़ोल्डर का आकार गिनें</translation>
    </message>
    <message>
        <source>Cancel</source>
        <translation>रद्द करें</translation>
    </message>
    <message numerus="yes">
        <source>Cancelled after %n object(s)</source>
        <translation>
            <numerusform>%n ऑब्जेक्ट के बाद रद्द किया गया</numerusform>
            <numerusform>%n ऑब्जेक्ट के बाद रद्द किया गया</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>Updated %n object(s)</source>
        <translation>
            <numerusform>%n ऑब्जेक्ट अपडेट किया गया</numerusform>
            <numerusform>%n ऑब्जेक्ट अपडेट किए गए</numerusform>
        </translation>
    </message>
    <message>
        <source>Edit Objects</source>
        <translation>ऑब्जेक्ट संपादित करें</translation>
    </message>
    <message numerus="yes">
        <source>%1 of %n object(s) updated; %2 failed.</source>
        <translation>
            <numerusform>%n में से %1 ऑब्जेक्ट अपडेट किए गए; %2 विफल रहे।</numerusform>
            <numerusform>%n में से %1 ऑब्जेक्ट अपडेट किए गए; %2 विफल रहे।</numerusform>
        </translation>
    </message>
    <message>
        <source>Close the search results first</source>
        <translation>पहले खोज परिणाम बंद करें</translation>
    </message>
    <message numerus="yes">
        <source>Deleted %Ln item(s)…</source>
        <translation>
            <numerusform>%Ln आइटम हटाया गया…</numerusform>
            <numerusform>%Ln आइटम हटाए गए…</numerusform>
        </translation>
    </message>
    <message>
        <source>%1 and %2 before the error.</source>
        <comment>deleting a bucket: items deleted, uploads aborted</comment>
        <translation>त्रुटि से पहले %1 और %2।</translation>
    </message>
    <message numerus="yes">
        <source>%n item(s) deleted</source>
        <translation>
            <numerusform>%n आइटम हटाया गया</numerusform>
            <numerusform>%n आइटम हटाए गए</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>%n upload(s) aborted</source>
        <translation>
            <numerusform>%n अपलोड रद्द किया गया</numerusform>
            <numerusform>%n अपलोड रद्द किए गए</numerusform>
        </translation>
    </message>
    <message>
        <source>Versions can be shown inside S3 buckets</source>
        <translation>संस्करण S3 बकेट के भीतर दिखाए जा सकते हैं</translation>
    </message>
    <message>
        <source>&amp;View</source>
        <comment>action: view the current file (F3)</comment>
        <translation>देखें(&amp;V)</translation>
    </message>
    <message>
        <source>Edit Metadata, &amp;Tags, Storage…</source>
        <translation>मेटाडेटा, टैग, स्टोरेज संपादित करें(&amp;T)…</translation>
    </message>
    <message>
        <source>New &amp;Tab</source>
        <translation>नया टैब(&amp;T)</translation>
    </message>
    <message>
        <source>Open in New Ta&amp;b</source>
        <translation>नए टैब में खोलें(&amp;B)</translation>
    </message>
    <message>
        <source>&amp;Close Tab</source>
        <translation>टैब बंद करें(&amp;C)</translation>
    </message>
    <message>
        <source>Ne&amp;xt Tab</source>
        <translation>अगला टैब(&amp;X)</translation>
    </message>
    <message>
        <source>Pre&amp;vious Tab</source>
        <translation>पिछला टैब(&amp;V)</translation>
    </message>
    <message>
        <source>Rece&amp;nt Locations…</source>
        <translation>हाल के स्थान(&amp;N)…</translation>
    </message>
    <message>
        <source>&amp;Add Bookmark…</source>
        <translation>बुकमार्क जोड़ें(&amp;A)…</translation>
    </message>
    <message>
        <source>&amp;Manage Bookmarks…</source>
        <translation>बुकमार्क प्रबंधित करें(&amp;M)…</translation>
    </message>
    <message>
        <source>Command &amp;Palette…</source>
        <translation>कमांड पैलेट(&amp;P)…</translation>
    </message>
    <message>
        <source>&amp;Keyboard Shortcuts…</source>
        <translation>कीबोर्ड शॉर्टकट(&amp;K)…</translation>
    </message>
    <message>
        <source>Versioning has never been enabled on %1: each object has one version</source>
        <translation>%1 पर वर्शनिंग कभी सक्षम नहीं की गई: हर ऑब्जेक्ट का एक ही संस्करण है</translation>
    </message>
    <message>
        <source>Versioning is suspended on %1</source>
        <translation>%1 पर वर्शनिंग निलंबित है</translation>
    </message>
    <message>
        <source>Point-in-time browsing works inside S3 buckets</source>
        <translation>किसी समय-बिंदु के अनुसार ब्राउज़िंग S3 बकेट के भीतर काम करती है</translation>
    </message>
    <message>
        <source>Browse As Of</source>
        <translation>किसी समय के अनुसार ब्राउज़ करें</translation>
    </message>
    <message>
        <source>Show this bucket as it was at a point in time, rebuilt from its version history (versioned buckets only).</source>
        <translation>इस बकेट को उसके संस्करण इतिहास से पुनर्निर्मित करके वैसा दिखाएँ जैसा वह किसी समय-बिंदु पर था (केवल वर्शनिंग वाले बकेट)।</translation>
    </message>
    <message>
        <source>Date and time:</source>
        <translation>दिनांक और समय:</translation>
    </message>
    <message>
        <source>Back to Current</source>
        <translation>वर्तमान पर वापस जाएँ</translation>
    </message>
    <message>
        <source>Select an S3 object</source>
        <translation>कोई S3 ऑब्जेक्ट चुनें</translation>
    </message>
    <message>
        <source>Delete Versions</source>
        <translation>संस्करण हटाएँ</translation>
    </message>
    <message numerus="yes">
        <source>Permanently delete %n version(s)? This cannot be undone.</source>
        <translation>
            <numerusform>%n संस्करण को स्थायी रूप से हटाएँ? इसे पूर्ववत नहीं किया जा सकता।</numerusform>
            <numerusform>%n संस्करणों को स्थायी रूप से हटाएँ? इसे पूर्ववत नहीं किया जा सकता।</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>Deleted %n version(s)</source>
        <translation>
            <numerusform>%n संस्करण हटाया गया</numerusform>
            <numerusform>%n संस्करण हटाए गए</numerusform>
        </translation>
    </message>
    <message>
        <source>Select archived S3 objects or folders</source>
        <translation>आर्काइव किए गए S3 ऑब्जेक्ट या फ़ोल्डर चुनें</translation>
    </message>
    <message>
        <source>Requesting restores…</source>
        <translation>पुनर्स्थापना का अनुरोध किया जा रहा है…</translation>
    </message>
    <message numerus="yes">
        <source>Restore requested for %n object(s)</source>
        <translation>
            <numerusform>%n ऑब्जेक्ट के लिए पुनर्स्थापना का अनुरोध किया गया</numerusform>
            <numerusform>%n ऑब्जेक्ट के लिए पुनर्स्थापना का अनुरोध किया गया</numerusform>
        </translation>
    </message>
    <message>
        <source>%1; %2</source>
        <comment>restore summary: requested; skipped</comment>
        <translation>%1; %2</translation>
    </message>
    <message numerus="yes">
        <source>%n not archived, already restored or in progress</source>
        <translation>
            <numerusform>%n आर्काइव नहीं है, पहले ही पुनर्स्थापित है या प्रक्रिया में है</numerusform>
            <numerusform>%n आर्काइव नहीं हैं, पहले ही पुनर्स्थापित हैं या प्रक्रिया में हैं</numerusform>
        </translation>
    </message>
    <message>
        <source>Restore from Archive</source>
        <translation>आर्काइव से पुनर्स्थापित करें</translation>
    </message>
    <message numerus="yes">
        <source>%n failed.</source>
        <translation>
            <numerusform>%n विफल रहा।</numerusform>
            <numerusform>%n विफल रहे।</numerusform>
        </translation>
    </message>
    <message>
        <source>Open an S3 bucket first</source>
        <translation>पहले कोई S3 बकेट खोलें</translation>
    </message>
    <message>
        <source>Open an S3 connection first</source>
        <translation>पहले कोई S3 कनेक्शन खोलें</translation>
    </message>
    <message>
        <source>Creating bucket %1…</source>
        <translation>बकेट %1 बनाया जा रहा है…</translation>
    </message>
    <message>
        <source>New Bucket</source>
        <translation>नया बकेट</translation>
    </message>
    <message>
        <source>Could not create %1: %2</source>
        <translation>%1 नहीं बनाया जा सका: %2</translation>
    </message>
    <message>
        <source>Created bucket %1</source>
        <translation>बकेट %1 बनाया गया</translation>
    </message>
    <message>
        <source>Select a bucket or open one</source>
        <translation>कोई बकेट चुनें या खोलें</translation>
    </message>
    <message>
        <source>Checking the contents of %1…</source>
        <translation>%1 की सामग्री की जाँच हो रही है…</translation>
    </message>
    <message>
        <source>Deleting the contents of %1…</source>
        <translation>%1 की सामग्री हटाई जा रही है…</translation>
    </message>
    <message>
        <source>Deleted bucket %1</source>
        <translation>बकेट %1 हटाया गया</translation>
    </message>
    <message numerus="yes">
        <source>Cancelled; %n item(s) were deleted already</source>
        <translation>
            <numerusform>रद्द किया गया; %n आइटम पहले ही हटाया जा चुका था</numerusform>
            <numerusform>रद्द किया गया; %n आइटम पहले ही हटाए जा चुके थे</numerusform>
        </translation>
    </message>
    <message>
        <source>Could not delete the bucket %1.</source>
        <translation>बकेट %1 हटाया नहीं जा सका।</translation>
    </message>
    <message numerus="yes">
        <source>%n item(s) could not be deleted (retention, legal hold or permissions).</source>
        <translation>
            <numerusform>%n आइटम हटाया नहीं जा सका (रिटेंशन, लीगल होल्ड या अनुमतियाँ)।</numerusform>
            <numerusform>%n आइटम हटाए नहीं जा सके (रिटेंशन, लीगल होल्ड या अनुमतियाँ)।</numerusform>
        </translation>
    </message>
    <message>
        <source>Select an S3 object to share</source>
        <translation>साझा करने के लिए कोई S3 ऑब्जेक्ट चुनें</translation>
    </message>
    <message>
        <source>Open</source>
        <translation>खोलें</translation>
    </message>
    <message>
        <source>Open with Default Application</source>
        <translation>डिफ़ॉल्ट एप्लिकेशन से खोलें</translation>
    </message>
    <message>
        <source>Calculate Si&amp;ze</source>
        <translation>आकार गिनें(&amp;Z)</translation>
    </message>
    <message>
        <source>Make This Version Current</source>
        <translation>इस संस्करण को वर्तमान बनाएँ</translation>
    </message>
    <message>
        <source>Restore Version</source>
        <translation>संस्करण पुनर्स्थापित करें</translation>
    </message>
    <message>
        <source>Undelete</source>
        <translation>हटाना पूर्ववत करें</translation>
    </message>
    <message>
        <source>Nothing to copy</source>
        <translation>कॉपी करने के लिए कुछ नहीं</translation>
    </message>
    <message numerus="yes">
        <source>Copied %n line(s) to the clipboard</source>
        <translation>
            <numerusform>%n पंक्ति क्लिपबोर्ड पर कॉपी की गई</numerusform>
            <numerusform>%n पंक्तियाँ क्लिपबोर्ड पर कॉपी की गईं</numerusform>
        </translation>
    </message>
    <message>
        <source>Tab</source>
        <translation>Tab</translation>
    </message>
    <message>
        <source>Switch panel</source>
        <translation>पैनल बदलें</translation>
    </message>
    <message>
        <source>Enter / Backspace</source>
        <translation>Enter / Backspace</translation>
    </message>
    <message>
        <source>Open / parent folder</source>
        <translation>खोलें / पैरेंट फ़ोल्डर</translation>
    </message>
    <message>
        <source>Insert / Space</source>
        <translation>Insert / Space</translation>
    </message>
    <message>
        <source>Arrows</source>
        <translation>Arrows</translation>
    </message>
    <message>
        <source>Move the selection</source>
        <translation>चयन खिसकाएँ</translation>
    </message>
    <message>
        <source>Shift+Arrows</source>
        <translation>Shift+Arrows</translation>
    </message>
    <message>
        <source>Extend selection</source>
        <translation>चयन बढ़ाएँ</translation>
    </message>
    <message>
        <source>Type letters</source>
        <translation>अक्षर टाइप करें</translation>
    </message>
    <message>
        <source>Jump to name</source>
        <translation>नाम पर जाएँ</translation>
    </message>
    <message>
        <source>Check for Updates</source>
        <translation>अपडेट जाँचें</translation>
    </message>
    <message>
        <source>You have the latest version of S3 File Manager (%1).</source>
        <translation>आपके पास S3 File Manager का नवीनतम संस्करण (%1) है।</translation>
    </message>
    <message>
        <source>Update Available</source>
        <translation>अपडेट उपलब्ध है</translation>
    </message>
    <message>
        <source>S3 File Manager %1 is available. You have version %2.</source>
        <translation>S3 File Manager %1 उपलब्ध है। आपके पास संस्करण %2 है।</translation>
    </message>
    <message>
        <source>Download it from the release page and install it over the current version.</source>
        <translation>इसे रिलीज़ पेज से डाउनलोड करें और मौजूदा संस्करण के ऊपर इंस्टॉल करें।</translation>
    </message>
    <message>
        <source>Open Release Page</source>
        <translation>रिलीज़ पेज खोलें</translation>
    </message>
    <message>
        <source>About S3 File Manager</source>
        <translation>S3 फ़ाइल मैनेजर के बारे में</translation>
    </message>
    <message>
        <source>&lt;h3&gt;S3 File Manager %1&lt;/h3&gt;&lt;p&gt;Dual-panel file manager for Amazon S3 and S3-compatible storage.&lt;/p&gt;&lt;p&gt;Built with Qt %2 and the AWS SDK for C++.&lt;/p&gt;&lt;p&gt;MIT License&lt;/p&gt;</source>
        <translation>&lt;h3&gt;S3 फ़ाइल मैनेजर %1&lt;/h3&gt;&lt;p&gt;Amazon S3 और S3-संगत स्टोरेज के लिए दोहरे पैनल वाला फ़ाइल मैनेजर।&lt;/p&gt;&lt;p&gt;Qt %2 और AWS SDK for C++ से निर्मित।&lt;/p&gt;&lt;p&gt;MIT लाइसेंस&lt;/p&gt;</translation>
    </message>
    <message>
        <source>Unsaved Remote Edits</source>
        <translation>असहेजे रिमोट संपादन</translation>
    </message>
    <message>
        <source>Some edited files have changes that were not uploaded. Quit anyway?</source>
        <translation>कुछ संपादित फ़ाइलों में ऐसे परिवर्तन हैं जो अपलोड नहीं किए गए। फिर भी बाहर निकलें?</translation>
    </message>
    <message numerus="yes">
        <source>%n transfer(s) still running. Quit and continue them next time?</source>
        <translation>
            <numerusform>%n ट्रांसफ़र अभी भी चल रहा है। बाहर निकलें और इसे अगली बार जारी रखें?</numerusform>
            <numerusform>%n ट्रांसफ़र अभी भी चल रहे हैं। बाहर निकलें और इन्हें अगली बार जारी रखें?</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>%n transfer(s) still running. Quit and abandon them?</source>
        <translation>
            <numerusform>%n ट्रांसफ़र अभी भी चल रहा है। बाहर निकलें और इसे छोड़ दें?</numerusform>
            <numerusform>%n ट्रांसफ़र अभी भी चल रहे हैं। बाहर निकलें और इन्हें छोड़ दें?</numerusform>
        </translation>
    </message>
    <message>
        <source>Transfers Running</source>
        <translation>ट्रांसफ़र चल रहे हैं</translation>
    </message>
</context>
<context>
    <name>s3fm::MultipartUploadsDialog</name>
    <message numerus="yes">
        <source>%n minute(s)</source>
        <translation>
            <numerusform>%n मिनट</numerusform>
            <numerusform>%n मिनट</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>%n hour(s)</source>
        <translation>
            <numerusform>%n घंटा</numerusform>
            <numerusform>%n घंटे</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>%n day(s)</source>
        <translation>
            <numerusform>%n दिन</numerusform>
            <numerusform>%n दिन</numerusform>
        </translation>
    </message>
    <message>
        <source>Incomplete Multipart Uploads — %1</source>
        <translation>अधूरे मल्टीपार्ट अपलोड — %1</translation>
    </message>
    <message>
        <source>Interrupted uploads keep their parts (and their storage cost) until they are completed or aborted. A bucket lifecycle rule can abort them automatically.</source>
        <translation>बाधित अपलोड अपने पार्ट (और उनकी स्टोरेज लागत) तब तक बनाए रखते हैं जब तक वे पूर्ण या रद्द न हो जाएँ। बकेट का लाइफ़साइकल नियम उन्हें अपने-आप रद्द कर सकता है।</translation>
    </message>
    <message>
        <source>Key &amp;prefix:</source>
        <translation>कुंजी प्रीफ़िक्स(&amp;P):</translation>
    </message>
    <message>
        <source>(whole bucket)</source>
        <translation>(पूरा बकेट)</translation>
    </message>
    <message>
        <source>Refresh</source>
        <translation>रीफ़्रेश करें</translation>
    </message>
    <message>
        <source>Incomplete uploads</source>
        <translation>अधूरे अपलोड</translation>
    </message>
    <message>
        <source>Key</source>
        <translation>कुंजी</translation>
    </message>
    <message>
        <source>Started</source>
        <translation>शुरू हुआ</translation>
    </message>
    <message>
        <source>Age</source>
        <translation>आयु</translation>
    </message>
    <message>
        <source>Parts</source>
        <translation>पार्ट</translation>
    </message>
    <message>
        <source>Size</source>
        <translation>आकार</translation>
    </message>
    <message>
        <source>Storage class</source>
        <translation>स्टोरेज क्लास</translation>
    </message>
    <message>
        <source>Abort &amp;Selected…</source>
        <translation>चयनित रद्द करें(&amp;S)…</translation>
    </message>
    <message>
        <source>Abort &amp;All…</source>
        <translation>सभी रद्द करें(&amp;A)…</translation>
    </message>
    <message>
        <source>Upload ID: %1
Started by: %2</source>
        <translation>अपलोड ID: %1
शुरू करने वाला: %2</translation>
    </message>
    <message>
        <source>No incomplete uploads. (Some S3-compatible services list uploads only for an exact object key: enter it as the prefix.)</source>
        <translation>कोई अधूरा अपलोड नहीं। (कुछ S3-संगत सेवाएँ केवल सटीक ऑब्जेक्ट कुंजी के लिए अपलोड सूचीबद्ध करती हैं: उसे प्रीफ़िक्स के रूप में दर्ज करें।)</translation>
    </message>
    <message numerus="yes">
        <source>%n incomplete upload(s), %1 stored.</source>
        <translation>
            <numerusform>%n अधूरा अपलोड, %1 संग्रहीत।</numerusform>
            <numerusform>%n अधूरे अपलोड, %1 संग्रहीत।</numerusform>
        </translation>
    </message>
    <message>
        <source>Loading…</source>
        <translation>लोड हो रहा है…</translation>
    </message>
    <message>
        <source>Abort Uploads</source>
        <translation>अपलोड रद्द करें</translation>
    </message>
    <message numerus="yes">
        <source>Abort %n upload(s)? Their uploaded parts are deleted.</source>
        <translation>
            <numerusform>%n अपलोड रद्द करें? इसके अपलोड किए गए पार्ट हटा दिए जाएँगे।</numerusform>
            <numerusform>%n अपलोड रद्द करें? इनके अपलोड किए गए पार्ट हटा दिए जाएँगे।</numerusform>
        </translation>
    </message>
    <message>
        <source>Aborting…</source>
        <translation>रद्द किया जा रहा है…</translation>
    </message>
</context>
<context>
    <name>s3fm::ObjectEditDialog</name>
    <message>
        <source>Edit Objects</source>
        <translation>ऑब्जेक्ट संपादित करें</translation>
    </message>
    <message>
        <source>Change %1. Only checked sections are applied; folders include everything below them.</source>
        <translation>%1 बदलें। केवल चेक किए गए अनुभाग लागू होते हैं; फ़ोल्डरों में उनके नीचे का सब कुछ शामिल होता है।</translation>
    </message>
    <message>
        <source>Headers and metadata</source>
        <translation>हेडर और मेटाडेटा</translation>
    </message>
    <message>
        <source>(unchanged)</source>
        <translation>(अपरिवर्तित)</translation>
    </message>
    <message>
        <source>Content-Type:</source>
        <translation>Content-Type:</translation>
    </message>
    <message>
        <source>Cache-Control:</source>
        <translation>Cache-Control:</translation>
    </message>
    <message>
        <source>Content-Disposition:</source>
        <translation>Content-Disposition:</translation>
    </message>
    <message>
        <source>Content-Encoding:</source>
        <translation>Content-Encoding:</translation>
    </message>
    <message>
        <source>Content-Language:</source>
        <translation>Content-Language:</translation>
    </message>
    <message>
        <source>Expires:</source>
        <translation>Expires:</translation>
    </message>
    <message>
        <source>Set user metadata:</source>
        <translation>उपयोगकर्ता मेटाडेटा सेट करें:</translation>
    </message>
    <message>
        <source>Key</source>
        <translation>कुंजी</translation>
    </message>
    <message>
        <source>Value</source>
        <translation>मान</translation>
    </message>
    <message>
        <source>Replace all user metadata (otherwise merge)</source>
        <translation>सभी उपयोगकर्ता मेटाडेटा बदलें (अन्यथा मर्ज करें)</translation>
    </message>
    <message>
        <source>key-a, key-b</source>
        <translation>key-a, key-b</translation>
    </message>
    <message>
        <source>Remove keys:</source>
        <translation>कुंजियाँ हटाएँ:</translation>
    </message>
    <message>
        <source>Storage class</source>
        <translation>स्टोरेज क्लास</translation>
    </message>
    <message>
        <source>Encryption</source>
        <translation>एन्क्रिप्शन</translation>
    </message>
    <message>
        <source>Tags (replace the tag set)</source>
        <translation>टैग (टैग सेट बदलें)</translation>
    </message>
    <message>
        <source>Tag</source>
        <translation>टैग</translation>
    </message>
    <message>
        <source>Access control (canned ACL)</source>
        <translation>एक्सेस नियंत्रण (कैन्ड ACL)</translation>
    </message>
    <message>
        <source>&lt;small&gt;Headers, storage class and encryption are changed by copying each object onto itself (S3 cannot change them otherwise); that resets its ACL unless an ACL is set here too. Archived objects (Glacier, Deep Archive) must be restored first.&lt;/small&gt;</source>
        <translation>&lt;small&gt;हेडर, स्टोरेज क्लास और एन्क्रिप्शन हर ऑब्जेक्ट को उसी पर कॉपी करके बदले जाते हैं (S3 इन्हें किसी और तरीके से नहीं बदल सकता); इससे उसका ACL रीसेट हो जाता है, जब तक कि यहाँ भी ACL सेट न किया जाए। आर्काइव किए गए ऑब्जेक्ट (Glacier, Deep Archive) पहले पुनर्स्थापित करने होंगे।&lt;/small&gt;</translation>
    </message>
    <message>
        <source>Apply</source>
        <translation>लागू करें</translation>
    </message>
    <message>
        <source>Check at least one section to change.</source>
        <translation>बदलने के लिए कम से कम एक अनुभाग चेक करें।</translation>
    </message>
    <message>
        <source>Invalid metadata key &quot;%1&quot;: use letters, digits, &apos;-&apos;, &apos;_&apos; and &apos;.&apos;</source>
        <translation>अमान्य मेटाडेटा कुंजी &quot;%1&quot;: अक्षर, अंक, &apos;-&apos;, &apos;_&apos; और &apos;.&apos; का उपयोग करें</translation>
    </message>
</context>
<context>
    <name>s3fm::PanelTabs</name>
    <message>
        <source>Computer</source>
        <translation>कंप्यूटर</translation>
    </message>
    <message>
        <source>%1 (search)</source>
        <comment>tab title of search results; %1 is the folder searched</comment>
        <translation>%1 (खोज)</translation>
    </message>
    <message>
        <source>New Tab</source>
        <translation>नया टैब</translation>
    </message>
    <message>
        <source>Close Tab</source>
        <translation>टैब बंद करें</translation>
    </message>
    <message>
        <source>Close Other Tabs</source>
        <translation>अन्य टैब बंद करें</translation>
    </message>
</context>
<context>
    <name>s3fm::PanelWidget</name>
    <message>
        <source>Places and connections</source>
        <translation>स्थान और कनेक्शन</translation>
    </message>
    <message>
        <source>Home</source>
        <translation>होम</translation>
    </message>
    <message>
        <source>Root</source>
        <translation>रूट</translation>
    </message>
    <message>
        <source>Details…</source>
        <translation>विवरण…</translation>
    </message>
    <message>
        <source>Retry</source>
        <translation>पुनः प्रयास करें</translation>
    </message>
    <message>
        <source>Stop</source>
        <translation>रोकें</translation>
    </message>
    <message>
        <source>Stop searching (Esc)</source>
        <translation>खोज रोकें (Esc)</translation>
    </message>
    <message>
        <source>New Search…</source>
        <translation>नई खोज…</translation>
    </message>
    <message>
        <source>Close the search results</source>
        <translation>खोज परिणाम बंद करें</translation>
    </message>
    <message>
        <source>Filter (substring, or wildcards * ?) — Esc to close</source>
        <translation>फ़िल्टर (सबस्ट्रिंग, या वाइल्डकार्ड * ?) — बंद करने के लिए Esc</translation>
    </message>
    <message>
        <source>Filter</source>
        <translation>फ़िल्टर</translation>
    </message>
    <message>
        <source>Cannot search %1</source>
        <translation>%1 में नहीं खोजा जा सका</translation>
    </message>
    <message>
        <source>Search failed: %1</source>
        <translation>खोज विफल: %1</translation>
    </message>
    <message>
        <source>Search results: %1 in %2</source>
        <translation>खोज परिणाम: %2 में %1</translation>
    </message>
    <message>
        <source>Unknown address: %1</source>
        <translation>अज्ञात पता: %1</translation>
    </message>
    <message>
        <source>Invalid location: %1</source>
        <translation>अमान्य स्थान: %1</translation>
    </message>
    <message>
        <source>Cannot open %1: %2</source>
        <translation>%1 नहीं खोला जा सका: %2</translation>
    </message>
    <message>
        <source>%1 of %2 selected, %3</source>
        <translation>%2 में से %1 चयनित, %3</translation>
    </message>
    <message>
        <source>%1, %2, %3</source>
        <comment>panel status: folders, files, total size</comment>
        <translation>%1, %2, %3</translation>
    </message>
    <message numerus="yes">
        <source>%n file(s)</source>
        <translation>
            <numerusform>%n फ़ाइल</numerusform>
            <numerusform>%n फ़ाइलें</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>%n folder(s)</source>
        <translation>
            <numerusform>%n फ़ोल्डर</numerusform>
            <numerusform>%n फ़ोल्डर</numerusform>
        </translation>
    </message>
    <message>
        <source>[As of %1] </source>
        <translation>[%1 के अनुसार] </translation>
    </message>
    <message>
        <source>[All versions] </source>
        <translation>[सभी संस्करण] </translation>
    </message>
    <message>
        <source> — searching… (%1 scanned)</source>
        <translation> — खोज रहा है… (%1 जाँचे गए)</translation>
    </message>
    <message numerus="yes">
        <source> — search stopped at %n result(s)</source>
        <translation>
            <numerusform> — %n परिणाम पर खोज रोकी गई</numerusform>
            <numerusform> — %n परिणामों पर खोज रोकी गई</numerusform>
        </translation>
    </message>
    <message>
        <source> — search stopped</source>
        <translation> — खोज रोकी गई</translation>
    </message>
    <message>
        <source> — %1 scanned</source>
        <translation> — %1 जाँचे गए</translation>
    </message>
    <message>
        <source> — compared: %1</source>
        <translation> — तुलना: %1</translation>
    </message>
    <message>
        <source> — calculating folder sizes… (Esc to stop)</source>
        <translation> — फ़ोल्डरों का आकार गिना जा रहा है… (रोकने के लिए Esc)</translation>
    </message>
    <message>
        <source> — loading…</source>
        <translation> — लोड हो रहा है…</translation>
    </message>
    <message>
        <source> — more items available (scroll down)</source>
        <translation> — और आइटम उपलब्ध हैं (नीचे स्क्रॉल करें)</translation>
    </message>
</context>
<context>
    <name>s3fm::PresignDialog</name>
    <message>
        <source>Share Link — %1</source>
        <translation>लिंक साझा करें — %1</translation>
    </message>
    <message>
        <source>Download (GET)</source>
        <translation>डाउनलोड (GET)</translation>
    </message>
    <message>
        <source>Upload / replace (PUT)</source>
        <translation>अपलोड / बदलें (PUT)</translation>
    </message>
    <message>
        <source>Allows:</source>
        <translation>अनुमति देता है:</translation>
    </message>
    <message>
        <source>Time unit</source>
        <translation>समय की इकाई</translation>
    </message>
    <message>
        <source>minutes</source>
        <translation>मिनट</translation>
    </message>
    <message>
        <source>hours</source>
        <translation>घंटे</translation>
    </message>
    <message>
        <source>days</source>
        <translation>दिन</translation>
    </message>
    <message>
        <source>&amp;Valid for:</source>
        <translation>मान्य अवधि(&amp;V):</translation>
    </message>
    <message>
        <source>Presigned URL</source>
        <translation>पूर्व-हस्ताक्षरित URL</translation>
    </message>
    <message>
        <source>&amp;Copy URL</source>
        <translation>URL कॉपी करें(&amp;C)</translation>
    </message>
    <message>
        <source>Show &amp;QR Code</source>
        <translation>QR कोड दिखाएँ(&amp;Q)</translation>
    </message>
    <message>
        <source>Presigned URLs are valid for at most 7 days; the expiry was shortened.</source>
        <translation>प्रीसाइन्ड URL अधिकतम 7 दिनों के लिए मान्य होते हैं; समाप्ति अवधि छोटी कर दी गई।</translation>
    </message>
    <message>
        <source>Expires %1</source>
        <translation>%1 को समाप्त होगा</translation>
    </message>
    <message>
        <source>These are temporary credentials (session token, SSO or assumed role): the URL stops working when they expire.</source>
        <translation>ये अस्थायी क्रेडेंशियल हैं (सत्र टोकन, SSO या assumed role): इनके समाप्त होने पर URL काम करना बंद कर देगा।</translation>
    </message>
    <message>
        <source>The expiry was shortened to match them.</source>
        <translation>समाप्ति अवधि को इनके अनुसार छोटा कर दिया गया।</translation>
    </message>
</context>
<context>
    <name>s3fm::Preview</name>
    <message>
        <source>%1 at line %2, column %3</source>
        <translation>पंक्ति %2, स्तंभ %3 पर %1</translation>
    </message>
</context>
<context>
    <name>s3fm::PropertiesDialog</name>
    <message>
        <source>Apply</source>
        <translation>लागू करें</translation>
    </message>
    <message>
        <source>Properties — %1</source>
        <translation>गुण — %1</translation>
    </message>
    <message>
        <source>General</source>
        <translation>सामान्य</translation>
    </message>
    <message>
        <source>Metadata</source>
        <translation>मेटाडेटा</translation>
    </message>
    <message>
        <source>Tags</source>
        <translation>टैग</translation>
    </message>
    <message>
        <source>Storage &amp;&amp; Encryption</source>
        <translation>स्टोरेज &amp;&amp; एन्क्रिप्शन</translation>
    </message>
    <message>
        <source>Permissions</source>
        <translation>अनुमतियाँ</translation>
    </message>
    <message>
        <source>Object Lock</source>
        <translation>ऑब्जेक्ट लॉक</translation>
    </message>
    <message>
        <source>Checksums</source>
        <translation>चेकसम</translation>
    </message>
    <message>
        <source>All headers</source>
        <translation>सभी हेडर</translation>
    </message>
    <message>
        <source>Key</source>
        <translation>कुंजी</translation>
    </message>
    <message>
        <source>Value</source>
        <translation>मान</translation>
    </message>
    <message>
        <source>Content-Type:</source>
        <translation>Content-Type:</translation>
    </message>
    <message>
        <source>Cache-Control:</source>
        <translation>Cache-Control:</translation>
    </message>
    <message>
        <source>Content-Disposition:</source>
        <translation>Content-Disposition:</translation>
    </message>
    <message>
        <source>Content-Encoding:</source>
        <translation>Content-Encoding:</translation>
    </message>
    <message>
        <source>Content-Language:</source>
        <translation>Content-Language:</translation>
    </message>
    <message>
        <source>Expires:</source>
        <translation>Expires:</translation>
    </message>
    <message>
        <source>User metadata (x-amz-meta-…):</source>
        <translation>उपयोगकर्ता मेटाडेटा (x-amz-meta-…):</translation>
    </message>
    <message>
        <source>&lt;small&gt;S3 stores headers with the object: applying copies the object onto itself. Its ACL is reset to the bucket default; tags are kept.&lt;/small&gt;</source>
        <translation>&lt;small&gt;S3 हेडर को ऑब्जेक्ट के साथ संग्रहीत करता है: लागू करने पर ऑब्जेक्ट उसी पर कॉपी होता है। इसका ACL बकेट डिफ़ॉल्ट पर रीसेट हो जाता है; टैग बने रहते हैं।&lt;/small&gt;</translation>
    </message>
    <message>
        <source>Tag</source>
        <translation>टैग</translation>
    </message>
    <message>
        <source>&lt;small&gt;Up to 10 tags; keys up to 128 and values up to 256 characters.&lt;/small&gt;</source>
        <translation>&lt;small&gt;अधिकतम 10 टैग; कुंजियाँ अधिकतम 128 और मान अधिकतम 256 वर्ण।&lt;/small&gt;</translation>
    </message>
    <message>
        <source>Storage class:</source>
        <translation>स्टोरेज क्लास:</translation>
    </message>
    <message>
        <source>Encryption:</source>
        <translation>एन्क्रिप्शन:</translation>
    </message>
    <message>
        <source>Customer Key (SSE-C)…</source>
        <translation>ग्राहक कुंजी (SSE-C)…</translation>
    </message>
    <message>
        <source>Owner:</source>
        <translation>स्वामी:</translation>
    </message>
    <message>
        <source>Grantee</source>
        <translation>अनुदान प्राप्तकर्ता</translation>
    </message>
    <message>
        <source>Type</source>
        <translation>प्रकार</translation>
    </message>
    <message>
        <source>Permission</source>
        <translation>अनुमति</translation>
    </message>
    <message>
        <source>Replace with canned ACL:</source>
        <translation>कैन्ड ACL से बदलें:</translation>
    </message>
    <message>
        <source>None</source>
        <translation>कोई नहीं</translation>
    </message>
    <message>
        <source>Governance (can be lifted with special permission)</source>
        <translation>गवर्नेंस (विशेष अनुमति से हटाया जा सकता है)</translation>
    </message>
    <message>
        <source>Compliance (cannot be shortened or removed)</source>
        <translation>कंप्लायंस (छोटा या हटाया नहीं जा सकता)</translation>
    </message>
    <message>
        <source>Retention mode:</source>
        <translation>रिटेंशन मोड:</translation>
    </message>
    <message>
        <source>Retain until:</source>
        <translation>इस तक रिटेन करें:</translation>
    </message>
    <message>
        <source>Bypass governance mode (needed to shorten or remove a governance retention)</source>
        <translation>गवर्नेंस मोड बायपास करें (गवर्नेंस रिटेंशन को छोटा करने या हटाने के लिए आवश्यक)</translation>
    </message>
    <message>
        <source>Legal hold</source>
        <translation>लीगल होल्ड</translation>
    </message>
    <message>
        <source>Algorithm</source>
        <translation>एल्गोरिदम</translation>
    </message>
    <message>
        <source>Stored</source>
        <translation>संग्रहीत</translation>
    </message>
    <message>
        <source>Local file</source>
        <translation>स्थानीय फ़ाइल</translation>
    </message>
    <message>
        <source>Result</source>
        <translation>परिणाम</translation>
    </message>
    <message>
        <source>Compare with Local File…</source>
        <translation>स्थानीय फ़ाइल से तुलना करें…</translation>
    </message>
    <message>
        <source>Loading…</source>
        <translation>लोड हो रहा है…</translation>
    </message>
    <message>
        <source>Could not load the object: %1</source>
        <translation>ऑब्जेक्ट लोड नहीं किया जा सका: %1</translation>
    </message>
    <message>
        <source>Could not load metadata: %1</source>
        <translation>मेटाडेटा लोड नहीं किया जा सका: %1</translation>
    </message>
    <message>
        <source>Location:</source>
        <translation>स्थान:</translation>
    </message>
    <message>
        <source>File</source>
        <translation>फ़ाइल</translation>
    </message>
    <message>
        <source>File (%1)</source>
        <translation>फ़ाइल (%1)</translation>
    </message>
    <message>
        <source>Folder (prefix)</source>
        <translation>फ़ोल्डर (प्रीफ़िक्स)</translation>
    </message>
    <message>
        <source>Folder</source>
        <translation>फ़ोल्डर</translation>
    </message>
    <message>
        <source>Bucket</source>
        <translation>बकेट</translation>
    </message>
    <message>
        <source>Connection</source>
        <translation>कनेक्शन</translation>
    </message>
    <message>
        <source>Type:</source>
        <translation>प्रकार:</translation>
    </message>
    <message>
        <source>Size:</source>
        <translation>आकार:</translation>
    </message>
    <message>
        <source>Modified:</source>
        <translation>संशोधित:</translation>
    </message>
    <message>
        <source>Link target:</source>
        <translation>लिंक लक्ष्य:</translation>
    </message>
    <message>
        <source>Permissions:</source>
        <translation>अनुमतियाँ:</translation>
    </message>
    <message>
        <source>Hidden:</source>
        <translation>छिपा हुआ:</translation>
    </message>
    <message>
        <source>Yes</source>
        <translation>हाँ</translation>
    </message>
    <message>
        <source>ETag:</source>
        <translation>ETag:</translation>
    </message>
    <message>
        <source>Version ID:</source>
        <translation>संस्करण ID:</translation>
    </message>
    <message>
        <source>Region:</source>
        <translation>क्षेत्र:</translation>
    </message>
    <message>
        <source>S3 URI:</source>
        <translation>S3 URI:</translation>
    </message>
    <message>
        <source>URL:</source>
        <translation>URL:</translation>
    </message>
    <message>
        <source>ARN:</source>
        <translation>ARN:</translation>
    </message>
    <message>
        <source>Tags are not available: %1</source>
        <translation>टैग उपलब्ध नहीं हैं: %1</translation>
    </message>
    <message>
        <source>&lt;small&gt;This object is archived; changing its storage class needs a restored copy.&lt;/small&gt;</source>
        <translation>&lt;small&gt;यह ऑब्जेक्ट आर्काइव किया गया है; इसकी स्टोरेज क्लास बदलने के लिए पुनर्स्थापित प्रतिलिपि आवश्यक है।&lt;/small&gt;</translation>
    </message>
    <message>
        <source>&lt;small&gt;Changing these copies the object onto itself.&lt;/small&gt;</source>
        <translation>&lt;small&gt;इन्हें बदलने पर ऑब्जेक्ट उसी पर कॉपी होता है।&lt;/small&gt;</translation>
    </message>
    <message>
        <source>ACLs are disabled for this bucket (Object Ownership: bucket owner enforced). Use bucket policies to grant access.</source>
        <translation>इस बकेट के लिए ACL अक्षम हैं (ऑब्जेक्ट स्वामित्व: बकेट स्वामी लागू)। एक्सेस देने के लिए बकेट पॉलिसी का उपयोग करें।</translation>
    </message>
    <message>
        <source>The ACL is not available: %1</source>
        <translation>ACL उपलब्ध नहीं है: %1</translation>
    </message>
    <message>
        <source>Object Ownership: %1</source>
        <translation>ऑब्जेक्ट स्वामित्व: %1</translation>
    </message>
    <message>
        <source>Object Lock state is not available: %1</source>
        <translation>ऑब्जेक्ट लॉक की स्थिति उपलब्ध नहीं है: %1</translation>
    </message>
    <message>
        <source>Object Lock is not enabled on this bucket (it can only be enabled when the bucket is created).</source>
        <translation>इस बकेट पर ऑब्जेक्ट लॉक सक्षम नहीं है (इसे केवल बकेट बनाते समय सक्षम किया जा सकता है)।</translation>
    </message>
    <message>
        <source>Retained in %1 mode until %2.</source>
        <translation>%1 मोड में %2 तक रिटेन किया गया।</translation>
    </message>
    <message>
        <source>No retention is set on this version.</source>
        <translation>इस संस्करण पर कोई रिटेंशन सेट नहीं है।</translation>
    </message>
    <message>
        <source>Applying…</source>
        <translation>लागू किया जा रहा है…</translation>
    </message>
    <message>
        <source>Invalid metadata key &quot;%1&quot;: use letters, digits, &apos;-&apos;, &apos;_&apos; and &apos;.&apos;</source>
        <translation>अमान्य मेटाडेटा कुंजी &quot;%1&quot;: अक्षर, अंक, &apos;-&apos;, &apos;_&apos; और &apos;.&apos; का उपयोग करें</translation>
    </message>
    <message>
        <source>Metadata saved.</source>
        <translation>मेटाडेटा सहेजा गया।</translation>
    </message>
    <message>
        <source>Tags saved.</source>
        <translation>टैग सहेजे गए।</translation>
    </message>
    <message>
        <source>Nothing changed.</source>
        <translation>कुछ नहीं बदला।</translation>
    </message>
    <message>
        <source>Storage settings saved.</source>
        <translation>स्टोरेज सेटिंग्स सहेजी गईं।</translation>
    </message>
    <message>
        <source>ACL set to %1.</source>
        <translation>ACL को %1 पर सेट किया गया।</translation>
    </message>
    <message>
        <source>Object Lock settings saved.</source>
        <translation>ऑब्जेक्ट लॉक सेटिंग्स सहेजी गईं।</translation>
    </message>
    <message>
        <source>Compare with Local File</source>
        <translation>स्थानीय फ़ाइल से तुलना करें</translation>
    </message>
    <message>
        <source>Computing checksums of %1…</source>
        <translation>%1 के चेकसम की गणना हो रही है…</translation>
    </message>
    <message>
        <source>Match</source>
        <translation>मेल खाता है</translation>
    </message>
    <message>
        <source>DIFFERENT</source>
        <translation>भिन्न</translation>
    </message>
    <message>
        <source>The object has no checksum that can be compared.</source>
        <translation>ऑब्जेक्ट में तुलना करने योग्य कोई चेकसम नहीं है।</translation>
    </message>
    <message>
        <source>The local file matches the object.</source>
        <translation>स्थानीय फ़ाइल ऑब्जेक्ट से मेल खाती है।</translation>
    </message>
    <message>
        <source>The local file differs from the object.</source>
        <translation>स्थानीय फ़ाइल ऑब्जेक्ट से भिन्न है।</translation>
    </message>
    <message>
        <source>Customer keys need a saved connection.</source>
        <translation>ग्राहक कुंजियों के लिए सहेजा गया कनेक्शन आवश्यक है।</translation>
    </message>
</context>
<context>
    <name>s3fm::Provider</name>
    <message>
        <source>Version listings are not supported here</source>
        <translation>यहाँ संस्करण सूचियाँ समर्थित नहीं हैं</translation>
    </message>
    <message>
        <source>Partial reads are not supported here</source>
        <translation>यहाँ आंशिक पठन समर्थित नहीं है</translation>
    </message>
</context>
<context>
    <name>s3fm::ProxySettings</name>
    <message>
        <source>Enter the proxy address, for example http://proxy.example.com:3128.</source>
        <translation>प्रॉक्सी का पता दर्ज करें, जैसे http://proxy.example.com:3128.</translation>
    </message>
    <message>
        <source>Enter the user name in its own field: the address must not contain it.</source>
        <translation>उपयोगकर्ता नाम उसके अपने फ़ील्ड में दर्ज करें: पते में यह नहीं होना चाहिए।</translation>
    </message>
    <message>
        <source>The proxy address must look like http://host:port or https://host:port.</source>
        <translation>प्रॉक्सी का पता http://host:port या https://host:port जैसा होना चाहिए।</translation>
    </message>
    <message>
        <source>Could not read the proxy password</source>
        <translation>प्रॉक्सी पासवर्ड पढ़ा नहीं जा सका</translation>
    </message>
</context>
<context>
    <name>s3fm::QuickViewDock</name>
    <message>
        <source>Quick View</source>
        <translation>त्वरित दृश्य</translation>
    </message>
    <message>
        <source>Automatic</source>
        <translation>स्वचालित</translation>
    </message>
    <message>
        <source>Text</source>
        <translation>टेक्स्ट</translation>
    </message>
    <message>
        <source>Formatted (JSON, CSV)</source>
        <translation>स्वरूपित (JSON, CSV)</translation>
    </message>
    <message>
        <source>Hex</source>
        <translation>हेक्स</translation>
    </message>
    <message>
        <source>Image</source>
        <translation>छवि</translation>
    </message>
    <message>
        <source>View &amp;as:</source>
        <translation>इस रूप में देखें(&amp;A):</translation>
    </message>
    <message>
        <source>&amp;Wrap lines</source>
        <translation>पंक्तियाँ लपेटें(&amp;W)</translation>
    </message>
    <message>
        <source>Load &amp;More</source>
        <translation>और लोड करें(&amp;M)</translation>
    </message>
    <message>
        <source>Read the next %1 of the file</source>
        <translation>फ़ाइल के अगले %1 पढ़ें</translation>
    </message>
    <message>
        <source>Select a file to see it here.</source>
        <translation>यहाँ देखने के लिए कोई फ़ाइल चुनें।</translation>
    </message>
    <message>
        <source>A delete marker: this version has no content.</source>
        <translation>एक डिलीट मार्कर: इस संस्करण में कोई सामग्री नहीं है।</translation>
    </message>
    <message>
        <source>A folder. Quick View shows the content of files.</source>
        <translation>एक फ़ोल्डर। त्वरित दृश्य फ़ाइलों की सामग्री दिखाता है।</translation>
    </message>
    <message>
        <source>Quick View shows the content of files.</source>
        <translation>त्वरित दृश्य फ़ाइलों की सामग्री दिखाता है।</translation>
    </message>
    <message>
        <source>The image is too large for Quick View (%1, the limit is %2). Press F3 to view it, or choose another view.</source>
        <translation>छवि त्वरित दृश्य के लिए बहुत बड़ी है (%1, सीमा %2 है)। इसे देखने के लिए F3 दबाएँ, या कोई दूसरा दृश्य चुनें।</translation>
    </message>
    <message>
        <source>Loading…</source>
        <translation>लोड हो रहा है…</translation>
    </message>
    <message>
        <source>No provider for this location</source>
        <translation>इस स्थान के लिए कोई प्रदाता नहीं</translation>
    </message>
    <message>
        <source>Cannot read more: %1</source>
        <translation>और नहीं पढ़ा जा सका: %1</translation>
    </message>
    <message>
        <source>Cannot show the file: %1</source>
        <translation>फ़ाइल नहीं दिखाई जा सकी: %1</translation>
    </message>
    <message>
        <source>The image is too large for Quick View (%1, the limit is %2).</source>
        <translation>छवि त्वरित दृश्य के लिए बहुत बड़ी है (%1, सीमा %2 है)।</translation>
    </message>
    <message>
        <source>Not an image Qt can read; shown as hex.</source>
        <translation>ऐसी छवि नहीं जिसे Qt पढ़ सके; हेक्स के रूप में दिखाई गई।</translation>
    </message>
    <message>
        <source>Load the whole file to format it.</source>
        <translation>स्वरूपित करने के लिए पूरी फ़ाइल लोड करें।</translation>
    </message>
    <message>
        <source>Not valid JSON: %1</source>
        <translation>अमान्य JSON: %1</translation>
    </message>
    <message numerus="yes">
        <source>first %n row(s)</source>
        <translation>
            <numerusform>पहली %n पंक्ति</numerusform>
            <numerusform>पहली %n पंक्तियाँ</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>%n row(s)</source>
        <translation>
            <numerusform>%n पंक्ति</numerusform>
            <numerusform>%n पंक्तियाँ</numerusform>
        </translation>
    </message>
    <message>
        <source>Empty file</source>
        <translation>खाली फ़ाइल</translation>
    </message>
    <message>
        <source>version %1</source>
        <translation>संस्करण %1</translation>
    </message>
    <message>
        <source>First %1 of %2</source>
        <translation>%2 में से पहले %1</translation>
    </message>
    <message>
        <source>First %1</source>
        <translation>पहले %1</translation>
    </message>
</context>
<context>
    <name>s3fm::RemoteFiles</name>
    <message>
        <source>S3 File Manager</source>
        <translation>S3 फ़ाइल मैनेजर</translation>
    </message>
    <message>
        <source>No provider</source>
        <translation>कोई प्रदाता नहीं</translation>
    </message>
    <message>
        <source>Cannot create a temporary directory</source>
        <translation>अस्थायी डायरेक्टरी नहीं बनाई जा सकी</translation>
    </message>
    <message>
        <source>Large File</source>
        <translation>बड़ी फ़ाइल</translation>
    </message>
    <message>
        <source>&quot;%1&quot; is %2. Download it to a temporary file?</source>
        <translation>&quot;%1&quot; का आकार %2 है। इसे अस्थायी फ़ाइल में डाउनलोड करें?</translation>
    </message>
    <message>
        <source>Older versions cannot be edited; restore the version first</source>
        <translation>पुराने संस्करण संपादित नहीं किए जा सकते; पहले संस्करण पुनर्स्थापित करें</translation>
    </message>
    <message>
        <source>Downloading %1…</source>
        <translation>%1 डाउनलोड हो रहा है…</translation>
    </message>
    <message>
        <source>Cancel</source>
        <translation>रद्द करें</translation>
    </message>
    <message>
        <source>Cannot download %1</source>
        <translation>%1 डाउनलोड नहीं किया जा सका</translation>
    </message>
    <message>
        <source>No application to open this file</source>
        <translation>इस फ़ाइल को खोलने के लिए कोई एप्लिकेशन नहीं</translation>
    </message>
    <message>
        <source>No application to edit this file</source>
        <translation>इस फ़ाइल को संपादित करने के लिए कोई एप्लिकेशन नहीं</translation>
    </message>
    <message>
        <source>Upload Changes</source>
        <translation>परिवर्तन अपलोड करें</translation>
    </message>
    <message>
        <source>&quot;%1&quot; was modified. Upload it to %2?</source>
        <translation>&quot;%1&quot; संशोधित की गई। इसे %2 पर अपलोड करें?</translation>
    </message>
    <message>
        <source>Remote File Changed</source>
        <translation>रिमोट फ़ाइल बदली गई</translation>
    </message>
    <message>
        <source>%1 was changed on the server since you opened it. Overwrite it with your version?</source>
        <translation>आपके खोलने के बाद से %1 सर्वर पर बदल गई है। इसे अपने संस्करण से ओवरराइट करें?</translation>
    </message>
    <message>
        <source>Cannot upload %1</source>
        <translation>%1 अपलोड नहीं किया जा सका</translation>
    </message>
</context>
<context>
    <name>s3fm::RestoreArchiveDialog</name>
    <message>
        <source>Restore from Archive</source>
        <translation>आर्काइव से पुनर्स्थापित करें</translation>
    </message>
    <message>
        <source>Request a temporary, readable copy of %1. The archived object stays where it is; the copy is billed at the bucket&apos;s standard rate until it expires.</source>
        <translation>%1 की एक अस्थायी, पढ़ने योग्य प्रतिलिपि का अनुरोध करें। आर्काइव किया गया ऑब्जेक्ट अपनी जगह पर रहता है; प्रतिलिपि का बिल उसकी समाप्ति तक बकेट की मानक दर पर लगता है।</translation>
    </message>
    <message numerus="yes">
        <source> day(s)</source>
        <translation>
            <numerusform> दिन</numerusform>
            <numerusform> दिन</numerusform>
        </translation>
    </message>
    <message>
        <source>Keep the copy for:</source>
        <translation>प्रतिलिपि इतने समय तक रखें:</translation>
    </message>
    <message>
        <source>Standard (Glacier: 3–5 hours, Deep Archive: within 12 hours)</source>
        <translation>मानक (Glacier: 3–5 घंटे, Deep Archive: 12 घंटे के भीतर)</translation>
    </message>
    <message>
        <source>Bulk (cheapest; 5–12 hours, Deep Archive: within 48 hours)</source>
        <translation>बल्क (सबसे सस्ता; 5–12 घंटे, Deep Archive: 48 घंटे के भीतर)</translation>
    </message>
    <message>
        <source>Expedited (Glacier only; 1–5 minutes, most expensive)</source>
        <translation>त्वरित (केवल Glacier; 1–5 मिनट, सबसे महँगा)</translation>
    </message>
    <message>
        <source>Retrieval tier:</source>
        <translation>पुनर्प्राप्ति टियर:</translation>
    </message>
    <message>
        <source>Request Restore</source>
        <translation>पुनर्स्थापना का अनुरोध करें</translation>
    </message>
</context>
<context>
    <name>s3fm::S3BucketService</name>
    <message>
        <source>Unknown object ownership setting</source>
        <translation>अज्ञात ऑब्जेक्ट स्वामित्व सेटिंग</translation>
    </message>
</context>
<context>
    <name>s3fm::S3BucketTypes</name>
    <message>
        <source>JSON syntax error at line %1, column %2: %3</source>
        <translation>पंक्ति %1, स्तंभ %2 पर JSON सिंटैक्स त्रुटि: %3</translation>
    </message>
    <message>
        <source>Unknown field &quot;%1&quot; in %2</source>
        <translation>%2 में अज्ञात फ़ील्ड &quot;%1&quot;</translation>
    </message>
    <message>
        <source>Versioning</source>
        <translation>वर्शनिंग</translation>
    </message>
    <message>
        <source>Default encryption</source>
        <translation>डिफ़ॉल्ट एन्क्रिप्शन</translation>
    </message>
    <message>
        <source>Lifecycle rules</source>
        <translation>लाइफ़साइकल नियम</translation>
    </message>
    <message>
        <source>CORS</source>
        <translation>CORS</translation>
    </message>
    <message>
        <source>Bucket policy</source>
        <translation>बकेट पॉलिसी</translation>
    </message>
    <message>
        <source>Public access block</source>
        <translation>सार्वजनिक एक्सेस ब्लॉक</translation>
    </message>
    <message>
        <source>Tags</source>
        <translation>टैग</translation>
    </message>
    <message>
        <source>Static website hosting</source>
        <translation>स्टैटिक वेबसाइट होस्टिंग</translation>
    </message>
    <message>
        <source>Object Lock</source>
        <translation>ऑब्जेक्ट लॉक</translation>
    </message>
    <message>
        <source>Object Ownership</source>
        <translation>ऑब्जेक्ट स्वामित्व</translation>
    </message>
    <message>
        <source>Bucket names must be 3 to 63 characters long.</source>
        <translation>बकेट के नाम 3 से 63 वर्णों के होने चाहिए।</translation>
    </message>
    <message>
        <source>Bucket names can contain only lowercase letters, digits, dots and hyphens.</source>
        <translation>बकेट के नामों में केवल छोटे अक्षर, अंक, बिंदु और हाइफ़न हो सकते हैं।</translation>
    </message>
    <message>
        <source>Bucket names must begin and end with a letter or digit.</source>
        <translation>बकेट के नाम किसी अक्षर या अंक से शुरू और समाप्त होने चाहिए।</translation>
    </message>
    <message>
        <source>Bucket names must not contain two adjacent dots.</source>
        <translation>बकेट के नामों में लगातार दो बिंदु नहीं होने चाहिए।</translation>
    </message>
    <message>
        <source>Bucket names must not look like an IP address.</source>
        <translation>बकेट के नाम IP पते जैसे नहीं दिखने चाहिए।</translation>
    </message>
    <message>
        <source>Bucket names must not start with &quot;%1&quot; (reserved by AWS).</source>
        <translation>बकेट के नाम &quot;%1&quot; से शुरू नहीं होने चाहिए (AWS द्वारा आरक्षित)।</translation>
    </message>
    <message>
        <source>Bucket names must not end with &quot;%1&quot; (reserved by AWS).</source>
        <translation>बकेट के नाम &quot;%1&quot; पर समाप्त नहीं होने चाहिए (AWS द्वारा आरक्षित)।</translation>
    </message>
    <message>
        <source>Names with dots do not work with virtual-hosted HTTPS addressing (the TLS certificate does not match) or Transfer Acceleration.</source>
        <translation>बिंदु वाले नाम वर्चुअल-होस्टेड HTTPS एड्रेसिंग (TLS प्रमाणपत्र मेल नहीं खाता) या Transfer Acceleration के साथ काम नहीं करते।</translation>
    </message>
    <message>
        <source>Rule IDs can have at most 255 characters.</source>
        <translation>नियम ID में अधिकतम 255 वर्ण हो सकते हैं।</translation>
    </message>
    <message>
        <source>A rule needs at least one action: a transition, an expiration, or aborting incomplete uploads.</source>
        <translation>नियम में कम से कम एक क्रिया होनी चाहिए: ट्रांज़िशन, समाप्ति, या अधूरे अपलोड रद्द करना।</translation>
    </message>
    <message>
        <source>The minimum object size must be smaller than the maximum.</source>
        <translation>न्यूनतम ऑब्जेक्ट आकार अधिकतम से छोटा होना चाहिए।</translation>
    </message>
    <message>
        <source>Tag keys must have 1 to 128 characters.</source>
        <translation>टैग कुंजियों में 1 से 128 वर्ण होने चाहिए।</translation>
    </message>
    <message>
        <source>Tag values can have at most 256 characters.</source>
        <translation>टैग मानों में अधिकतम 256 वर्ण हो सकते हैं।</translation>
    </message>
    <message>
        <source>A rule that filters on tags cannot abort incomplete uploads (uploads have no tags).</source>
        <translation>टैग पर फ़िल्टर करने वाला नियम अधूरे अपलोड रद्द नहीं कर सकता (अपलोड के टैग नहीं होते)।</translation>
    </message>
    <message>
        <source>A rule that filters on tags cannot remove expired delete markers.</source>
        <translation>टैग पर फ़िल्टर करने वाला नियम समाप्त डिलीट मार्कर नहीं हटा सकता।</translation>
    </message>
    <message>
        <source>Objects can expire after 1 day at the earliest.</source>
        <translation>ऑब्जेक्ट की अवधि सबसे पहले 1 दिन बाद समाप्त हो सकती है।</translation>
    </message>
    <message>
        <source>Choose either a number of days or a date for the expiration.</source>
        <translation>समाप्ति के लिए दिनों की संख्या या कोई तारीख में से एक चुनें।</translation>
    </message>
    <message>
        <source>Removing expired delete markers cannot be combined with expiring current versions in the same rule.</source>
        <translation>समाप्त डिलीट मार्कर हटाने को एक ही नियम में वर्तमान संस्करणों की समाप्ति के साथ नहीं जोड़ा जा सकता।</translation>
    </message>
    <message>
        <source>Unknown transition storage class &quot;%1&quot;.</source>
        <translation>अज्ञात ट्रांज़िशन स्टोरेज क्लास &quot;%1&quot;।</translation>
    </message>
    <message>
        <source>Two transitions to %1.</source>
        <translation>%1 में दो ट्रांज़िशन।</translation>
    </message>
    <message>
        <source>Each transition needs a number of days or a date.</source>
        <translation>हर ट्रांज़िशन के लिए दिनों की संख्या या कोई तारीख आवश्यक है।</translation>
    </message>
    <message>
        <source>Objects can move to %1 after 30 days at the earliest.</source>
        <translation>ऑब्जेक्ट सबसे पहले 30 दिन बाद %1 में जा सकते हैं।</translation>
    </message>
    <message>
        <source>Use either days or dates for all transitions and the expiration of a rule.</source>
        <translation>किसी नियम के सभी ट्रांज़िशन और समाप्ति के लिए या तो दिन या तारीखें उपयोग करें।</translation>
    </message>
    <message>
        <source>The expiration must come after the last transition.</source>
        <translation>समाप्ति अंतिम ट्रांज़िशन के बाद होनी चाहिए।</translation>
    </message>
    <message>
        <source>Two noncurrent-version transitions to %1.</source>
        <translation>%1 में दो गैर-वर्तमान-संस्करण ट्रांज़िशन।</translation>
    </message>
    <message>
        <source>Noncurrent versions can move after 1 day at the earliest.</source>
        <translation>गैर-वर्तमान संस्करण सबसे पहले 1 दिन बाद ले जाए जा सकते हैं।</translation>
    </message>
    <message>
        <source>The number of newer versions to keep must be between 1 and 100.</source>
        <translation>रखे जाने वाले नए संस्करणों की संख्या 1 से 100 के बीच होनी चाहिए।</translation>
    </message>
    <message>
        <source>Noncurrent versions can be deleted after 1 day at the earliest.</source>
        <translation>गैर-वर्तमान संस्करण सबसे पहले 1 दिन बाद हटाए जा सकते हैं।</translation>
    </message>
    <message>
        <source>Keeping newer noncurrent versions needs a noncurrent expiration.</source>
        <translation>नए गैर-वर्तमान संस्करण रखने के लिए गैर-वर्तमान समाप्ति आवश्यक है।</translation>
    </message>
    <message>
        <source>Incomplete uploads can be aborted after 1 day at the earliest.</source>
        <translation>अधूरे अपलोड सबसे पहले 1 दिन बाद रद्द किए जा सकते हैं।</translation>
    </message>
    <message>
        <source>prefix &quot;%1&quot;</source>
        <translation>प्रीफ़िक्स &quot;%1&quot;</translation>
    </message>
    <message>
        <source>tag %1=%2</source>
        <translation>टैग %1=%2</translation>
    </message>
    <message>
        <source>larger than %1</source>
        <translation>%1 से बड़ा</translation>
    </message>
    <message>
        <source>smaller than %1</source>
        <translation>%1 से छोटा</translation>
    </message>
    <message>
        <source>Whole bucket</source>
        <translation>पूरा बकेट</translation>
    </message>
    <message>
        <source>to %1 after %2 d</source>
        <translation>%2 दिन बाद %1 में</translation>
    </message>
    <message>
        <source>to %1 on %2</source>
        <translation>%2 को %1 में</translation>
    </message>
    <message>
        <source>expire after %1 d</source>
        <translation>%1 दिन बाद समाप्त</translation>
    </message>
    <message>
        <source>expire on %1</source>
        <translation>%1 को समाप्त</translation>
    </message>
    <message>
        <source>remove expired delete markers</source>
        <translation>समाप्त डिलीट मार्कर हटाएँ</translation>
    </message>
    <message>
        <source>noncurrent to %1 after %2 d</source>
        <translation>गैर-वर्तमान %2 दिन बाद %1 में</translation>
    </message>
    <message>
        <source>delete noncurrent after %1 d (keep %2)</source>
        <translation>गैर-वर्तमान %1 दिन बाद हटाएँ (%2 रखें)</translation>
    </message>
    <message>
        <source>delete noncurrent after %1 d</source>
        <translation>गैर-वर्तमान %1 दिन बाद हटाएँ</translation>
    </message>
    <message>
        <source>abort uploads after %1 d</source>
        <translation>अपलोड %1 दिन बाद रद्द करें</translation>
    </message>
    <message>
        <source>A bucket can have at most 1000 lifecycle rules.</source>
        <translation>एक बकेट में अधिकतम 1000 लाइफ़साइकल नियम हो सकते हैं।</translation>
    </message>
    <message>
        <source>Rule %1</source>
        <translation>नियम %1</translation>
    </message>
    <message>
        <source>Rule &quot;%1&quot;</source>
        <translation>नियम &quot;%1&quot;</translation>
    </message>
    <message>
        <source>%1: another rule has the same ID.</source>
        <translation>%1: किसी अन्य नियम की ID समान है।</translation>
    </message>
    <message>
        <source>the configuration</source>
        <translation>कॉन्फ़िगरेशन</translation>
    </message>
    <message>
        <source>rule %1</source>
        <translation>नियम %1</translation>
    </message>
    <message>
        <source>%1 is not an object</source>
        <translation>%1 एक ऑब्जेक्ट नहीं है</translation>
    </message>
    <message>
        <source>%1: Status must be &quot;Enabled&quot; or &quot;Disabled&quot;</source>
        <translation>%1: Status &quot;Enabled&quot; या &quot;Disabled&quot; होना चाहिए</translation>
    </message>
    <message>
        <source> filter</source>
        <translation> फ़िल्टर</translation>
    </message>
    <message>
        <source>A CORS rule needs at least one allowed origin.</source>
        <translation>CORS नियम में कम से कम एक अनुमत ओरिजिन होना चाहिए।</translation>
    </message>
    <message>
        <source>A CORS rule needs at least one allowed method.</source>
        <translation>CORS नियम में कम से कम एक अनुमत मेथड होना चाहिए।</translation>
    </message>
    <message>
        <source>Unsupported method &quot;%1&quot; (use GET, PUT, POST, DELETE or HEAD).</source>
        <translation>असमर्थित मेथड &quot;%1&quot; (GET, PUT, POST, DELETE या HEAD का उपयोग करें)।</translation>
    </message>
    <message>
        <source>Invalid origin &quot;%1&quot;: at most one &quot;*&quot; wildcard.</source>
        <translation>अमान्य ओरिजिन &quot;%1&quot;: अधिकतम एक &quot;*&quot; वाइल्डकार्ड।</translation>
    </message>
    <message>
        <source>Invalid header &quot;%1&quot;: at most one &quot;*&quot; wildcard.</source>
        <translation>अमान्य हेडर &quot;%1&quot;: अधिकतम एक &quot;*&quot; वाइल्डकार्ड।</translation>
    </message>
    <message>
        <source>The max age cannot be negative.</source>
        <translation>अधिकतम आयु ऋणात्मक नहीं हो सकती।</translation>
    </message>
    <message>
        <source>A bucket can have at most 100 CORS rules.</source>
        <translation>एक बकेट में अधिकतम 100 CORS नियम हो सकते हैं।</translation>
    </message>
    <message>
        <source>Rule %1: %2</source>
        <translation>नियम %1: %2</translation>
    </message>
    <message>
        <source>A policy must be a JSON object.</source>
        <translation>पॉलिसी एक JSON ऑब्जेक्ट होनी चाहिए।</translation>
    </message>
    <message>
        <source>No &quot;Version&quot;: add &quot;Version&quot;: &quot;2012-10-17&quot; (without it, policy variables do not work).</source>
        <translation>कोई &quot;Version&quot; नहीं: &quot;Version&quot;: &quot;2012-10-17&quot; जोड़ें (इसके बिना पॉलिसी वेरिएबल काम नहीं करते)।</translation>
    </message>
    <message>
        <source>Unknown policy version &quot;%1&quot; (use &quot;2012-10-17&quot;).</source>
        <translation>अज्ञात पॉलिसी संस्करण &quot;%1&quot; (&quot;2012-10-17&quot; का उपयोग करें)।</translation>
    </message>
    <message>
        <source>Version &quot;2008-10-17&quot; is outdated; use &quot;2012-10-17&quot;.</source>
        <translation>संस्करण &quot;2008-10-17&quot; पुराना है; &quot;2012-10-17&quot; का उपयोग करें।</translation>
    </message>
    <message>
        <source>The policy needs a &quot;Statement&quot; (an object or an array of objects).</source>
        <translation>पॉलिसी में एक &quot;Statement&quot; होना चाहिए (एक ऑब्जेक्ट या ऑब्जेक्ट का array)।</translation>
    </message>
    <message>
        <source>The policy has no statements.</source>
        <translation>पॉलिसी में कोई स्टेटमेंट नहीं है।</translation>
    </message>
    <message>
        <source>Statement %1 is not an object.</source>
        <translation>स्टेटमेंट %1 एक ऑब्जेक्ट नहीं है।</translation>
    </message>
    <message>
        <source>Statement %1</source>
        <translation>स्टेटमेंट %1</translation>
    </message>
    <message>
        <source>Statement &quot;%1&quot;</source>
        <translation>स्टेटमेंट &quot;%1&quot;</translation>
    </message>
    <message>
        <source>%1: the Sid is used twice.</source>
        <translation>%1: Sid दो बार उपयोग किया गया है।</translation>
    </message>
    <message>
        <source>%1: &quot;Effect&quot; must be &quot;Allow&quot; or &quot;Deny&quot;.</source>
        <translation>%1: &quot;Effect&quot; &quot;Allow&quot; या &quot;Deny&quot; होना चाहिए।</translation>
    </message>
    <message>
        <source>%1: bucket policies need a &quot;Principal&quot;.</source>
        <translation>%1: बकेट पॉलिसी के लिए &quot;Principal&quot; आवश्यक है।</translation>
    </message>
    <message>
        <source>%1: &quot;Action&quot; is missing.</source>
        <translation>%1: &quot;Action&quot; मौजूद नहीं है।</translation>
    </message>
    <message>
        <source>%1: &quot;Resource&quot; is missing.</source>
        <translation>%1: &quot;Resource&quot; मौजूद नहीं है।</translation>
    </message>
    <message>
        <source>%1: &quot;%2&quot; is not an S3 action.</source>
        <translation>%1: &quot;%2&quot; एक S3 एक्शन नहीं है।</translation>
    </message>
    <message>
        <source>%1: &quot;%2&quot; is not an S3 resource ARN.</source>
        <translation>%1: &quot;%2&quot; एक S3 रिसोर्स ARN नहीं है।</translation>
    </message>
    <message>
        <source>%1: &quot;%2&quot; is not in this bucket (%3).</source>
        <translation>%1: &quot;%2&quot; इस बकेट (%3) में नहीं है।</translation>
    </message>
    <message>
        <source>%1 grants access to everyone (Principal &quot;*&quot; without a condition).</source>
        <translation>%1 सभी को एक्सेस देता है (बिना शर्त के Principal &quot;*&quot;)।</translation>
    </message>
    <message>
        <source>Public read (anyone can download objects)</source>
        <translation>सार्वजनिक पठन (कोई भी ऑब्जेक्ट डाउनलोड कर सकता है)</translation>
    </message>
    <message>
        <source>Deny requests without TLS</source>
        <translation>TLS के बिना अनुरोध अस्वीकार करें</translation>
    </message>
    <message>
        <source>Read-only access for another AWS account</source>
        <translation>किसी अन्य AWS खाते के लिए केवल-पठन एक्सेस</translation>
    </message>
    <message>
        <source>Redirecting all requests cannot be combined with documents or routing rules.</source>
        <translation>सभी अनुरोधों के रीडायरेक्ट को दस्तावेज़ों या रूटिंग नियमों के साथ नहीं जोड़ा जा सकता।</translation>
    </message>
    <message>
        <source>The redirect protocol must be http or https.</source>
        <translation>रीडायरेक्ट प्रोटोकॉल http या https होना चाहिए।</translation>
    </message>
    <message>
        <source>Website hosting needs an index document (or a redirect of all requests).</source>
        <translation>वेबसाइट होस्टिंग के लिए इंडेक्स दस्तावेज़ (या सभी अनुरोधों का रीडायरेक्ट) आवश्यक है।</translation>
    </message>
    <message>
        <source>The index document must not contain &quot;/&quot; (it is a suffix appended to folder requests).</source>
        <translation>इंडेक्स दस्तावेज़ में &quot;/&quot; नहीं होना चाहिए (यह फ़ोल्डर अनुरोधों में जोड़ा जाने वाला प्रत्यय है)।</translation>
    </message>
    <message>
        <source>Each routing rule needs a redirect.</source>
        <translation>हर रूटिंग नियम के लिए एक रीडायरेक्ट आवश्यक है।</translation>
    </message>
    <message>
        <source>A routing rule can replace the key or the key prefix, not both.</source>
        <translation>रूटिंग नियम कुंजी या कुंजी प्रीफ़िक्स में से किसी एक को बदल सकता है, दोनों को नहीं।</translation>
    </message>
    <message>
        <source>Routing rules must be a JSON array.</source>
        <translation>रूटिंग नियम एक JSON array होने चाहिए।</translation>
    </message>
    <message>
        <source>routing rule %1</source>
        <translation>रूटिंग नियम %1</translation>
    </message>
    <message>
        <source>The retention mode must be GOVERNANCE or COMPLIANCE.</source>
        <translation>रिटेंशन मोड GOVERNANCE या COMPLIANCE होना चाहिए।</translation>
    </message>
    <message>
        <source>Default retention needs Object Lock to be enabled on the bucket.</source>
        <translation>डिफ़ॉल्ट रिटेंशन के लिए बकेट पर ऑब्जेक्ट लॉक सक्षम होना आवश्यक है।</translation>
    </message>
    <message>
        <source>Set the default retention period in days or in years (one of them).</source>
        <translation>डिफ़ॉल्ट रिटेंशन अवधि दिनों में या वर्षों में (इनमें से एक) सेट करें।</translation>
    </message>
    <message>
        <source>The default retention period can be at most 100 years.</source>
        <translation>डिफ़ॉल्ट रिटेंशन अवधि अधिकतम 100 वर्ष हो सकती है।</translation>
    </message>
    <message>
        <source>A bucket can have at most 50 tags.</source>
        <translation>एक बकेट में अधिकतम 50 टैग हो सकते हैं।</translation>
    </message>
</context>
<context>
    <name>s3fm::S3Errors</name>
    <message>
        <source>The session credentials have expired</source>
        <translation>सत्र क्रेडेंशियल की अवधि समाप्त हो गई है</translation>
    </message>
    <message>
        <source>For an AWS SSO profile sign in again (aws sso login --profile &lt;name&gt;); otherwise renew the session token in Connections &gt; Manage Connections. Then refresh.</source>
        <translation>AWS SSO प्रोफ़ाइल के लिए फिर से साइन इन करें (aws sso login --profile &lt;name&gt;); अन्यथा कनेक्शन &gt; कनेक्शन प्रबंधित करें में सत्र टोकन नवीनीकृत करें। फिर रीफ़्रेश करें।</translation>
    </message>
    <message>
        <source>Authentication failed: check the access key and secret</source>
        <translation>प्रमाणीकरण विफल: एक्सेस कुंजी और सीक्रेट जाँचें</translation>
    </message>
    <message>
        <source>Correct the access key and secret in Connections &gt; Manage Connections; Test Connection there checks them.</source>
        <translation>कनेक्शन &gt; कनेक्शन प्रबंधित करें में एक्सेस कुंजी और सीक्रेट ठीक करें; वहाँ &quot;कनेक्शन जाँचें&quot; उन्हें जाँचता है।</translation>
    </message>
    <message>
        <source>The computer&apos;s clock differs too much from the server&apos;s time</source>
        <translation>कंप्यूटर की घड़ी सर्वर के समय से बहुत अलग है</translation>
    </message>
    <message>
        <source>Set the system clock to the correct time (turn on automatic time synchronization).</source>
        <translation>सिस्टम घड़ी को सही समय पर सेट करें (स्वचालित समय सिंक्रनाइज़ेशन चालू करें)।</translation>
    </message>
    <message>
        <source>The object does not exist</source>
        <translation>ऑब्जेक्ट मौजूद नहीं है</translation>
    </message>
    <message>
        <source>The bucket does not exist</source>
        <translation>बकेट मौजूद नहीं है</translation>
    </message>
    <message>
        <source>Check the bucket name; the bucket may have been deleted. Refresh the bucket list.</source>
        <translation>बकेट का नाम जाँचें; हो सकता है बकेट हटा दिया गया हो। बकेट सूची रीफ़्रेश करें।</translation>
    </message>
    <message>
        <source>The multipart upload does not exist</source>
        <translation>मल्टीपार्ट अपलोड मौजूद नहीं है</translation>
    </message>
    <message>
        <source>The object is archived; request a restore (S3 &gt; Restore from Archive) and wait until it is available</source>
        <translation>ऑब्जेक्ट आर्काइव किया गया है; पुनर्स्थापना का अनुरोध करें (S3 &gt; आर्काइव से पुनर्स्थापित करें) और उसके उपलब्ध होने तक प्रतीक्षा करें</translation>
    </message>
    <message>
        <source>Access denied</source>
        <translation>एक्सेस अस्वीकृत</translation>
    </message>
    <message>
        <source>The object is encrypted with a KMS key these credentials may not use. Ask for kms:Decrypt (and kms:GenerateDataKey for uploads) on that key.</source>
        <translation>ऑब्जेक्ट एक ऐसी KMS कुंजी से एन्क्रिप्ट है जिसका उपयोग शायद ये क्रेडेंशियल नहीं कर सकते। उस कुंजी पर kms:Decrypt (और अपलोड के लिए kms:GenerateDataKey) माँगें।</translation>
    </message>
    <message>
        <source>These credentials lack a permission for this action, or a bucket policy denies it. Ask the bucket owner and give them the request ID below.</source>
        <translation>इन क्रेडेंशियल के पास इस कार्य की अनुमति नहीं है, या बकेट नीति इसे अस्वीकार करती है। बकेट के स्वामी से पूछें और उन्हें नीचे दी गई अनुरोध ID दें।</translation>
    </message>
    <message>
        <source>The bucket already exists</source>
        <translation>बकेट पहले से मौजूद है</translation>
    </message>
    <message>
        <source>Bucket names are global on AWS: choose another name.</source>
        <translation>AWS पर बकेट नाम वैश्विक होते हैं: कोई दूसरा नाम चुनें।</translation>
    </message>
    <message>
        <source>The bucket is not empty</source>
        <translation>बकेट खाली नहीं है</translation>
    </message>
    <message>
        <source>The service is throttling requests; try again later</source>
        <translation>सेवा अनुरोधों को सीमित कर रही है; बाद में फिर से प्रयास करें</translation>
    </message>
    <message>
        <source>Network error: could not reach the endpoint</source>
        <translation>नेटवर्क त्रुटि: एंडपॉइंट तक नहीं पहुँचा जा सका</translation>
    </message>
    <message>
        <source>The request timed out</source>
        <translation>अनुरोध का समय समाप्त हो गया</translation>
    </message>
    <message>
        <source>The bucket is in a different region than the one configured</source>
        <translation>बकेट कॉन्फ़िगर किए गए क्षेत्र से भिन्न क्षेत्र में है</translation>
    </message>
    <message>
        <source>Set the bucket&apos;s region in Connections &gt; Manage Connections.</source>
        <translation>कनेक्शन &gt; कनेक्शन प्रबंधित करें में बकेट का क्षेत्र सेट करें।</translation>
    </message>
    <message>
        <source>The bucket is in %1. Set that region in Connections &gt; Manage Connections.</source>
        <translation>बकेट %1 में है। कनेक्शन &gt; कनेक्शन प्रबंधित करें में वह क्षेत्र सेट करें।</translation>
    </message>
    <message>
        <source>The service does not support this operation</source>
        <translation>सेवा इस कार्रवाई का समर्थन नहीं करती</translation>
    </message>
    <message>
        <source>This S3-compatible service does not offer the feature.</source>
        <translation>यह S3-संगत सेवा यह सुविधा प्रदान नहीं करती।</translation>
    </message>
    <message>
        <source>Not found</source>
        <translation>नहीं मिला</translation>
    </message>
    <message>
        <source>The request was rejected as invalid</source>
        <translation>अनुरोध अमान्य के रूप में अस्वीकार किया गया</translation>
    </message>
    <message>
        <source>S3 request failed</source>
        <translation>S3 अनुरोध विफल रहा</translation>
    </message>
</context>
<context>
    <name>s3fm::S3ObjectService</name>
    <message>
        <source>Unknown canned ACL: %1</source>
        <translation>अज्ञात कैन्ड ACL: %1</translation>
    </message>
    <message>
        <source>Presigned URLs are for objects only</source>
        <translation>प्रीसाइन्ड URL केवल ऑब्जेक्ट के लिए हैं</translation>
    </message>
    <message>
        <source>Could not sign the URL (no usable credentials)</source>
        <translation>URL साइन नहीं किया जा सका (कोई उपयोगी क्रेडेंशियल नहीं)</translation>
    </message>
    <message>
        <source>Size</source>
        <translation>आकार</translation>
    </message>
    <message>
        <source>MD5 (ETag)</source>
        <translation>MD5 (ETag)</translation>
    </message>
</context>
<context>
    <name>s3fm::S3Provider</name>
    <message>
        <source>Not an S3 location</source>
        <translation>S3 स्थान नहीं है</translation>
    </message>
    <message>
        <source>No such object or folder: %1</source>
        <translation>ऐसा कोई ऑब्जेक्ट या फ़ोल्डर नहीं: %1</translation>
    </message>
    <message>
        <source>Creating buckets is not supported here</source>
        <translation>यहाँ बकेट बनाना समर्थित नहीं है</translation>
    </message>
    <message>
        <source>The bucket already exists</source>
        <translation>बकेट पहले से मौजूद है</translation>
    </message>
    <message>
        <source>Already exists: %1</source>
        <translation>पहले से मौजूद है: %1</translation>
    </message>
    <message>
        <source>Deleting buckets is not supported here</source>
        <translation>यहाँ बकेट हटाना समर्थित नहीं है</translation>
    </message>
    <message numerus="yes">
        <source>%n object(s) could not be deleted</source>
        <translation>
            <numerusform>%n ऑब्जेक्ट हटाया नहीं जा सका</numerusform>
            <numerusform>%n ऑब्जेक्ट हटाए नहीं जा सके</numerusform>
        </translation>
    </message>
    <message>
        <source>S3 has no rename; use copy and delete</source>
        <translation>S3 में नाम बदलने की सुविधा नहीं है; कॉपी और हटाएँ का उपयोग करें</translation>
    </message>
    <message>
        <source>Integrity check failed for %1</source>
        <translation>%1 की इंटीग्रिटी जाँच विफल रही</translation>
    </message>
    <message>
        <source>No SSE-C key is configured for bucket %1</source>
        <translation>बकेट %1 के लिए कोई SSE-C कुंजी कॉन्फ़िगर नहीं है</translation>
    </message>
    <message>
        <source>ETag %1 differs from the source&apos;s %2</source>
        <translation>ETag %1 स्रोत के %2 से भिन्न है</translation>
    </message>
    <message>
        <source>%1 bytes stored, %2 expected</source>
        <translation>%1 बाइट संग्रहीत, %2 अपेक्षित</translation>
    </message>
    <message>
        <source>Download incomplete: %1 of %2 bytes</source>
        <translation>डाउनलोड अधूरा: %2 में से %1 बाइट</translation>
    </message>
    <message>
        <source>MD5 %1 differs from the ETag %2</source>
        <translation>MD5 %1, ETag %2 से भिन्न है</translation>
    </message>
    <message>
        <source>Cannot replace %1</source>
        <translation>%1 को बदला नहीं जा सका</translation>
    </message>
    <message>
        <source>Cannot write %1</source>
        <translation>%1 लिखा नहीं जा सका</translation>
    </message>
    <message>
        <source>Not an object: %1</source>
        <translation>ऑब्जेक्ट नहीं है: %1</translation>
    </message>
    <message>
        <source>The server does not support partial reads (Range requests)</source>
        <translation>सर्वर आंशिक पठन (Range अनुरोध) का समर्थन नहीं करता</translation>
    </message>
    <message>
        <source>No such file: %1</source>
        <translation>ऐसी कोई फ़ाइल नहीं: %1</translation>
    </message>
    <message>
        <source>Is a directory: %1</source>
        <translation>यह एक डायरेक्टरी है: %1</translation>
    </message>
    <message>
        <source>Invalid destination: %1</source>
        <translation>अमान्य गंतव्य: %1</translation>
    </message>
    <message>
        <source>Cannot read %1</source>
        <translation>%1 पढ़ा नहीं जा सका</translation>
    </message>
    <message>
        <source>ETag %1 differs from the local MD5 %2</source>
        <translation>ETag %1 स्थानीय MD5 %2 से भिन्न है</translation>
    </message>
    <message>
        <source>Error reading %1</source>
        <translation>%1 पढ़ने में त्रुटि</translation>
    </message>
    <message>
        <source>ETag %1 differs from the expected %2</source>
        <translation>ETag %1 अपेक्षित %2 से भिन्न है</translation>
    </message>
</context>
<context>
    <name>s3fm::S3RootProvider</name>
    <message>
        <source>Not possible in the connection list</source>
        <translation>कनेक्शन सूची में संभव नहीं</translation>
    </message>
    <message>
        <source>Not an S3 location</source>
        <translation>S3 स्थान नहीं है</translation>
    </message>
    <message>
        <source>Unknown connection</source>
        <translation>अज्ञात कनेक्शन</translation>
    </message>
</context>
<context>
    <name>s3fm::S3Session</name>
    <message>
        <source>Could not get credentials for AWS profile &quot;%1&quot;. If it uses AWS SSO (IAM Identity Center), the session may have expired: run &quot;aws sso login&quot; and try again.</source>
        <translation>AWS प्रोफ़ाइल &quot;%1&quot; के लिए क्रेडेंशियल नहीं मिल सके। यदि यह AWS SSO (IAM Identity Center) का उपयोग करती है, तो सत्र की अवधि समाप्त हो गई हो सकती है: &quot;aws sso login&quot; चलाएँ और फिर से प्रयास करें।</translation>
    </message>
    <message>
        <source>No AWS credentials in the environment: set AWS_ACCESS_KEY_ID and AWS_SECRET_ACCESS_KEY before starting the application.</source>
        <translation>परिवेश में कोई AWS क्रेडेंशियल नहीं है: ऐप्लिकेशन शुरू करने से पहले AWS_ACCESS_KEY_ID और AWS_SECRET_ACCESS_KEY सेट करें।</translation>
    </message>
    <message>
        <source>No AWS credentials found (environment, ~/.aws profiles, SSO, web identity or instance metadata). If you use AWS SSO, run &quot;aws sso login&quot; and try again.</source>
        <translation>कोई AWS क्रेडेंशियल नहीं मिला (परिवेश, ~/.aws प्रोफ़ाइलें, SSO, वेब पहचान या इंस्टेंस मेटाडेटा)। यदि आप AWS SSO का उपयोग करते हैं, तो &quot;aws sso login&quot; चलाएँ और फिर से प्रयास करें।</translation>
    </message>
    <message>
        <source>No secret key is stored for this connection; edit the connection to enter it</source>
        <translation>इस कनेक्शन के लिए कोई सीक्रेट कुंजी संग्रहीत नहीं है; इसे दर्ज करने के लिए कनेक्शन संपादित करें</translation>
    </message>
    <message numerus="yes">
        <source>Connected: %n bucket(s) visible</source>
        <translation>
            <numerusform>कनेक्ट हो गया: %n बकेट दिखाई दे रहा है</numerusform>
            <numerusform>कनेक्ट हो गया: %n बकेट दिखाई दे रहे हैं</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>Connected (listing buckets is not permitted; %n pinned bucket(s) reachable)</source>
        <translation>
            <numerusform>कनेक्ट हो गया (बकेट सूचीबद्ध करने की अनुमति नहीं है; %n पिन किया गया बकेट पहुँच योग्य)</numerusform>
            <numerusform>कनेक्ट हो गया (बकेट सूचीबद्ध करने की अनुमति नहीं है; %n पिन किए गए बकेट पहुँच योग्य)</numerusform>
        </translation>
    </message>
</context>
<context>
    <name>s3fm::S3Types</name>
    <message>
        <source>None</source>
        <translation>कोई नहीं</translation>
    </message>
    <message>
        <source>SSE-S3 (AES-256, keys managed by S3)</source>
        <translation>SSE-S3 (AES-256, S3 द्वारा प्रबंधित कुंजियाँ)</translation>
    </message>
    <message>
        <source>SSE-KMS (AWS KMS key)</source>
        <translation>SSE-KMS (AWS KMS कुंजी)</translation>
    </message>
    <message>
        <source>SSE-C (customer-provided key)</source>
        <translation>SSE-C (ग्राहक द्वारा प्रदत्त कुंजी)</translation>
    </message>
    <message>
        <source>An object can have at most 10 tags.</source>
        <translation>एक ऑब्जेक्ट में अधिकतम 10 टैग हो सकते हैं।</translation>
    </message>
    <message>
        <source>Tag keys must have 1 to 128 characters.</source>
        <translation>टैग कुंजियों में 1 से 128 वर्ण होने चाहिए।</translation>
    </message>
    <message>
        <source>Tag values can have at most 256 characters.</source>
        <translation>टैग मानों में अधिकतम 256 वर्ण हो सकते हैं।</translation>
    </message>
    <message>
        <source>Tag keys must not start with &quot;aws:&quot;.</source>
        <translation>टैग कुंजियाँ &quot;aws:&quot; से शुरू नहीं होनी चाहिए।</translation>
    </message>
</context>
<context>
    <name>s3fm::S3VersionService</name>
    <message>
        <source>Not archived</source>
        <translation>आर्काइव नहीं किया गया</translation>
    </message>
    <message>
        <source>Archived; restore in progress</source>
        <translation>आर्काइव किया गया; पुनर्स्थापना प्रगति पर है</translation>
    </message>
    <message>
        <source>Archived; restored copy available until %1</source>
        <translation>आर्काइव किया गया; पुनर्स्थापित प्रतिलिपि %1 तक उपलब्ध है</translation>
    </message>
    <message>
        <source>Archived; restore it to read the data</source>
        <translation>आर्काइव किया गया; डेटा पढ़ने के लिए इसे पुनर्स्थापित करें</translation>
    </message>
    <message>
        <source>Not a version: %1</source>
        <translation>संस्करण नहीं है: %1</translation>
    </message>
    <message numerus="yes">
        <source>%n version(s) could not be deleted</source>
        <translation>
            <numerusform>%n संस्करण हटाया नहीं जा सका</numerusform>
            <numerusform>%n संस्करण हटाए नहीं जा सके</numerusform>
        </translation>
    </message>
    <message>
        <source>%1 is not deleted</source>
        <translation>%1 हटाया नहीं गया है</translation>
    </message>
    <message>
        <source>No versions of %1</source>
        <translation>%1 के कोई संस्करण नहीं</translation>
    </message>
    <message>
        <source>Unknown restore tier: %1</source>
        <translation>अज्ञात पुनर्स्थापना टियर: %1</translation>
    </message>
    <message>
        <source>Restore for at least one day</source>
        <translation>कम से कम एक दिन के लिए पुनर्स्थापित करें</translation>
    </message>
</context>
<context>
    <name>s3fm::Search</name>
    <message>
        <source>under &quot;%1&quot;</source>
        <translation>&quot;%1&quot; के अंतर्गत</translation>
    </message>
    <message>
        <source>≥ %1</source>
        <translation>≥ %1</translation>
    </message>
    <message>
        <source>≤ %1</source>
        <translation>≤ %1</translation>
    </message>
    <message>
        <source>modified after %1</source>
        <translation>%1 के बाद संशोधित</translation>
    </message>
    <message>
        <source>modified before %1</source>
        <translation>%1 से पहले संशोधित</translation>
    </message>
    <message>
        <source>, </source>
        <comment>separator between search criteria</comment>
        <translation>, </translation>
    </message>
    <message>
        <source>Invalid regular expression at position %1: %2</source>
        <translation>स्थान %1 पर अमान्य रेगुलर एक्सप्रेशन: %2</translation>
    </message>
    <message>
        <source>Invalid wildcard pattern &quot;%1&quot;: %2</source>
        <translation>अमान्य वाइल्डकार्ड पैटर्न &quot;%1&quot;: %2</translation>
    </message>
</context>
<context>
    <name>s3fm::SearchDialog</name>
    <message>
        <source>Find Files</source>
        <translation>फ़ाइलें खोजें</translation>
    </message>
    <message>
        <source>Search in:</source>
        <translation>इसमें खोजें:</translation>
    </message>
    <message>
        <source>e.g. *.log; report — empty: everything</source>
        <translation>जैसे *.log; report — खाली: सब कुछ</translation>
    </message>
    <message>
        <source>Wildcards: * any text, ? one character, [abc] one of these. Separate several patterns with &apos;;&apos;. Text without wildcards matches anywhere in the name.</source>
        <translation>वाइल्डकार्ड: * कोई भी टेक्स्ट, ? एक वर्ण, [abc] इनमें से एक। कई पैटर्न &apos;;&apos; से अलग करें। बिना वाइल्डकार्ड वाला टेक्स्ट नाम में कहीं भी मेल खाता है।</translation>
    </message>
    <message>
        <source>&amp;Name:</source>
        <translation>नाम(&amp;N):</translation>
    </message>
    <message>
        <source>Wildcards</source>
        <translation>वाइल्डकार्ड</translation>
    </message>
    <message>
        <source>Regular expression</source>
        <translation>रेगुलर एक्सप्रेशन</translation>
    </message>
    <message>
        <source>S&amp;yntax:</source>
        <translation>सिंटैक्स(&amp;Y):</translation>
    </message>
    <message>
        <source>&amp;Case sensitive</source>
        <translation>केस संवेदी(&amp;C)</translation>
    </message>
    <message>
        <source>Match the full &amp;path below the search folder</source>
        <translation>खोज फ़ोल्डर के नीचे पूरे पथ से मिलान करें(&amp;P)</translation>
    </message>
    <message>
        <source>Match &quot;2024/*.csv&quot; against &quot;logs/2024/a.csv&quot; instead of the name only; * then also matches &apos;/&apos;</source>
        <translation>केवल नाम के बजाय &quot;logs/2024/a.csv&quot; से &quot;2024/*.csv&quot; का मिलान करें; तब * &apos;/&apos; से भी मेल खाता है</translation>
    </message>
    <message>
        <source>e.g. logs/2024- (optional)</source>
        <translation>जैसे logs/2024- (वैकल्पिक)</translation>
    </message>
    <message>
        <source>Only paths below the search folder starting with this text are searched. On S3 the server filters by this key prefix, which is much faster than listing everything.</source>
        <translation>खोज फ़ोल्डर के नीचे केवल इस टेक्स्ट से शुरू होने वाले पथ खोजे जाते हैं। S3 पर सर्वर इस की प्रीफ़िक्स से फ़िल्टर करता है, जो सब कुछ सूचीबद्ध करने से बहुत तेज़ है।</translation>
    </message>
    <message>
        <source>Path p&amp;refix:</source>
        <translation>पथ प्रीफ़िक्स(&amp;R):</translation>
    </message>
    <message>
        <source>e.g. 10 MB</source>
        <translation>जैसे 10 MB</translation>
    </message>
    <message>
        <source>e.g. 1.5 GB</source>
        <translation>जैसे 1.5 GB</translation>
    </message>
    <message>
        <source>Size at &amp;least:</source>
        <translation>न्यूनतम आकार(&amp;L):</translation>
    </message>
    <message>
        <source>Size at m&amp;ost:</source>
        <translation>अधिकतम आकार(&amp;O):</translation>
    </message>
    <message>
        <source>Modified &amp;after:</source>
        <translation>इसके बाद संशोधित(&amp;A):</translation>
    </message>
    <message>
        <source>Modified &amp;before:</source>
        <translation>इससे पहले संशोधित(&amp;B):</translation>
    </message>
    <message>
        <source>Any</source>
        <translation>कोई भी</translation>
    </message>
    <message>
        <source>S&amp;torage class:</source>
        <translation>स्टोरेज क्लास(&amp;T):</translation>
    </message>
    <message>
        <source>Files and folders</source>
        <translation>फ़ाइलें और फ़ोल्डर</translation>
    </message>
    <message>
        <source>Files only</source>
        <translation>केवल फ़ाइलें</translation>
    </message>
    <message>
        <source>Folders only</source>
        <translation>केवल फ़ोल्डर</translation>
    </message>
    <message>
        <source>&amp;Include:</source>
        <translation>शामिल करें(&amp;I):</translation>
    </message>
    <message>
        <source>Include &amp;hidden files and folders</source>
        <translation>छिपी फ़ाइलें और फ़ोल्डर शामिल करें(&amp;H)</translation>
    </message>
    <message>
        <source>No limit</source>
        <translation>कोई सीमा नहीं</translation>
    </message>
    <message>
        <source>Ma&amp;ximum results:</source>
        <translation>अधिकतम परिणाम(&amp;X):</translation>
    </message>
    <message>
        <source>&amp;Search</source>
        <translation>खोजें(&amp;S)</translation>
    </message>
    <message>
        <source>&quot;%1&quot; is not a size (examples: 1500, 10 KB, 1.5 GB)</source>
        <translation>&quot;%1&quot; कोई आकार नहीं है (उदाहरण: 1500, 10 KB, 1.5 GB)</translation>
    </message>
    <message>
        <source>The minimum size is larger than the maximum size.</source>
        <translation>न्यूनतम आकार अधिकतम आकार से बड़ा है।</translation>
    </message>
    <message>
        <source>The &quot;after&quot; date is later than the &quot;before&quot; date.</source>
        <translation>&quot;बाद&quot; वाली तिथि &quot;पहले&quot; वाली तिथि से बाद की है।</translation>
    </message>
    <message>
        <source>Folders have no size, date or storage class: search for files to use these criteria.</source>
        <translation>फ़ोल्डरों का कोई आकार, तिथि या स्टोरेज क्लास नहीं होता: इन मानदंडों का उपयोग करने के लिए फ़ाइलें खोजें।</translation>
    </message>
    <message>
        <source>The path prefix cannot leave the search folder.</source>
        <translation>पथ प्रीफ़िक्स खोज फ़ोल्डर से बाहर नहीं जा सकता।</translation>
    </message>
</context>
<context>
    <name>s3fm::SecretStore</name>
    <message>
        <source>System keychain error</source>
        <translation>सिस्टम कीचेन त्रुटि</translation>
    </message>
    <message>
        <source>No secret stored in the system keychain</source>
        <translation>सिस्टम कीचेन में कोई सीक्रेट संग्रहीत नहीं है</translation>
    </message>
    <message>
        <source>Secret not found</source>
        <translation>सीक्रेट नहीं मिला</translation>
    </message>
</context>
<context>
    <name>s3fm::SettingsDialog</name>
    <message>
        <source>Settings</source>
        <translation>सेटिंग्स</translation>
    </message>
    <message>
        <source>&amp;General</source>
        <translation>सामान्य(&amp;G)</translation>
    </message>
    <message>
        <source>&amp;Transfers</source>
        <translation>स्थानांतरण(&amp;T)</translation>
    </message>
    <message>
        <source>&amp;Network</source>
        <translation>नेटवर्क(&amp;N)</translation>
    </message>
    <message>
        <source>System default (%1)</source>
        <translation>सिस्टम डिफ़ॉल्ट (%1)</translation>
    </message>
    <message>
        <source>&amp;Language:</source>
        <translation>भाषा(&amp;L):</translation>
    </message>
    <message>
        <source>&lt;small&gt;A new language is used after restarting S3 File Manager.&lt;/small&gt;</source>
        <translation>&lt;small&gt;नई भाषा S3 फ़ाइल मैनेजर को पुनः आरंभ करने के बाद लागू होगी।&lt;/small&gt;</translation>
    </message>
    <message>
        <source>Check for updates once a &amp;week</source>
        <translation>सप्ताह में एक बार अपडेट जाँचें(&amp;W)</translation>
    </message>
    <message>
        <source>Use the &amp;system proxy settings</source>
        <translation>सिस्टम की प्रॉक्सी सेटिंग्स का उपयोग करें(&amp;S)</translation>
    </message>
    <message>
        <source>N&amp;o proxy</source>
        <translation>कोई प्रॉक्सी नहीं(&amp;O)</translation>
    </message>
    <message>
        <source>&amp;Manual proxy:</source>
        <translation>मैनुअल प्रॉक्सी(&amp;M):</translation>
    </message>
    <message>
        <source>&lt;small&gt;From the http_proxy, https_proxy and no_proxy environment variables.&lt;/small&gt;</source>
        <translation>&lt;small&gt;http_proxy, https_proxy और no_proxy एनवायरनमेंट वैरिएबल से।&lt;/small&gt;</translation>
    </message>
    <message>
        <source>&amp;Address:</source>
        <translation>पता(&amp;A):</translation>
    </message>
    <message>
        <source>No authentication</source>
        <translation>कोई प्रमाणीकरण नहीं</translation>
    </message>
    <message>
        <source>&amp;User name:</source>
        <translation>उपयोगकर्ता नाम(&amp;U):</translation>
    </message>
    <message>
        <source>Stored in the system keychain</source>
        <translation>सिस्टम कीचेन में सहेजा गया</translation>
    </message>
    <message>
        <source>&amp;Password:</source>
        <translation>पासवर्ड(&amp;P):</translation>
    </message>
    <message>
        <source>&amp;Bypass for:</source>
        <translation>इनके लिए बाईपास(&amp;B):</translation>
    </message>
    <message>
        <source>&lt;small&gt;The proxy is used by every connection, from its next request on. Endpoints, timeouts and certificate checks are set per connection in Connections &amp;gt; Manage Connections.&lt;/small&gt;</source>
        <translation>&lt;small&gt;प्रॉक्सी का उपयोग हर कनेक्शन अपने अगले अनुरोध से करता है। एंडपॉइंट, टाइमआउट और प्रमाणपत्र जाँच हर कनेक्शन के लिए कनेक्शन &amp;gt; कनेक्शन प्रबंधित करें में सेट होते हैं।&lt;/small&gt;</translation>
    </message>
</context>
<context>
    <name>s3fm::Shortcuts</name>
    <message>
        <source>Use a single key combination.</source>
        <translation>एक ही कुंजी संयोजन उपयोग करें।</translation>
    </message>
    <message>
        <source>Press a key together with the modifiers.</source>
        <translation>संशोधक कुंजियों के साथ कोई कुंजी दबाएँ।</translation>
    </message>
    <message>
        <source>Ctrl+PgUp and Ctrl+PgDown open the parent and the current folder in the file list.</source>
        <translation>Ctrl+PgUp और Ctrl+PgDown फ़ाइल सूची में मूल फ़ोल्डर और वर्तमान फ़ोल्डर खोलते हैं।</translation>
    </message>
    <message>
        <source>Keys without Ctrl, Alt or Meta belong to the file list (typing a name jumps to it). Use a function key or add a modifier.</source>
        <translation>Ctrl, Alt या Meta के बिना कुंजियाँ फ़ाइल सूची के लिए हैं (नाम लिखने पर वहाँ पहुँचते हैं)। कोई फ़ंक्शन कुंजी उपयोग करें या संशोधक जोड़ें।</translation>
    </message>
</context>
<context>
    <name>s3fm::ShortcutsDialog</name>
    <message>
        <source>Keyboard Shortcuts</source>
        <translation>कीबोर्ड शॉर्टकट</translation>
    </message>
    <message>
        <source>Search commands or keys</source>
        <translation>कमांड या कुंजियाँ खोजें</translation>
    </message>
    <message>
        <source>Commands</source>
        <translation>कमांड</translation>
    </message>
    <message>
        <source>Command</source>
        <translation>कमांड</translation>
    </message>
    <message>
        <source>Menu</source>
        <translation>मेनू</translation>
    </message>
    <message>
        <source>Shortcuts</source>
        <translation>शॉर्टकट</translation>
    </message>
    <message>
        <source>&amp;Shortcut:</source>
        <translation>शॉर्टकट(&amp;S):</translation>
    </message>
    <message>
        <source>&amp;Alternative:</source>
        <translation>वैकल्पिक(&amp;A):</translation>
    </message>
    <message>
        <source>&amp;Default</source>
        <translation>डिफ़ॉल्ट(&amp;D)</translation>
    </message>
    <message>
        <source>Use the default shortcuts of this command</source>
        <translation>इस कमांड के डिफ़ॉल्ट शॉर्टकट उपयोग करें</translation>
    </message>
    <message>
        <source>&amp;Reset All</source>
        <translation>सभी रीसेट करें(&amp;R)</translation>
    </message>
    <message>
        <source>File list</source>
        <translation>फ़ाइल सूची</translation>
    </message>
    <message>
        <source>Built into the file list; cannot be changed</source>
        <translation>फ़ाइल सूची में अंतर्निहित; बदला नहीं जा सकता</translation>
    </message>
    <message>
        <source>Default: %1</source>
        <translation>डिफ़ॉल्ट: %1</translation>
    </message>
    <message>
        <source>Select a command to change its shortcuts.</source>
        <translation>शॉर्टकट बदलने के लिए कोई कमांड चुनें।</translation>
    </message>
    <message>
        <source>%1 cannot be used: %2</source>
        <translation>%1 उपयोग नहीं किया जा सकता: %2</translation>
    </message>
    <message>
        <source>%1 is used by &quot;%2&quot;. Use it for &quot;%3&quot; instead?</source>
        <translation>%1 का उपयोग &quot;%2&quot; करता है। इसके बजाय &quot;%3&quot; के लिए उपयोग करें?</translation>
    </message>
</context>
<context>
    <name>s3fm::SseKeyDialog</name>
    <message>
        <source>Customer Encryption Key (SSE-C)</source>
        <translation>ग्राहक एन्क्रिप्शन कुंजी (SSE-C)</translation>
    </message>
    <message>
        <source>SSE-C objects are encrypted with a 256-bit key that you keep. S3 does not store it: &lt;b&gt;if the key is lost, the objects cannot be read&lt;/b&gt;. The key is kept in the system keychain.</source>
        <translation>SSE-C ऑब्जेक्ट एक 256-बिट कुंजी से एन्क्रिप्ट किए जाते हैं जिसे आप अपने पास रखते हैं। S3 इसे संग्रहीत नहीं करता: &lt;b&gt;कुंजी खो जाने पर ऑब्जेक्ट पढ़े नहीं जा सकते&lt;/b&gt;। कुंजी सिस्टम कीचेन में रखी जाती है।</translation>
    </message>
    <message>
        <source>Customer key</source>
        <translation>ग्राहक कुंजी</translation>
    </message>
    <message>
        <source>base64 (44 characters) or 64 hex digits</source>
        <translation>base64 (44 वर्ण) या 64 हेक्स अंक</translation>
    </message>
    <message>
        <source>Show</source>
        <translation>दिखाएँ</translation>
    </message>
    <message>
        <source>Generate</source>
        <translation>जनरेट करें</translation>
    </message>
    <message>
        <source>Use for every bucket of this connection without its own key</source>
        <translation>इस कनेक्शन के उन सभी बकेट के लिए उपयोग करें जिनकी अपनी कुंजी नहीं है</translation>
    </message>
    <message>
        <source>Remove Key</source>
        <translation>कुंजी हटाएँ</translation>
    </message>
    <message>
        <source>A key is configured for bucket %1 (MD5 %2).</source>
        <translation>बकेट %1 के लिए एक कुंजी कॉन्फ़िगर है (MD5 %2)।</translation>
    </message>
    <message>
        <source>No key is configured for bucket %1.</source>
        <translation>बकेट %1 के लिए कोई कुंजी कॉन्फ़िगर नहीं है।</translation>
    </message>
    <message>
        <source>The key must be 32 bytes, as base64 or 64 hex digits.</source>
        <translation>कुंजी 32 बाइट की होनी चाहिए, base64 या 64 हेक्स अंकों के रूप में।</translation>
    </message>
    <message>
        <source>Remove the key for bucket %1? Objects encrypted with it cannot be read without it.</source>
        <translation>बकेट %1 की कुंजी हटाएँ? इससे एन्क्रिप्ट किए गए ऑब्जेक्ट इसके बिना पढ़े नहीं जा सकते।</translation>
    </message>
</context>
<context>
    <name>s3fm::Sync</name>
    <message>
        <source>only left</source>
        <translation>केवल बाईं ओर</translation>
    </message>
    <message>
        <source>only right</source>
        <translation>केवल दाईं ओर</translation>
    </message>
    <message>
        <source>left newer</source>
        <translation>बायाँ नया</translation>
    </message>
    <message>
        <source>right newer</source>
        <translation>दायाँ नया</translation>
    </message>
    <message>
        <source>different</source>
        <translation>भिन्न</translation>
    </message>
    <message>
        <source>identical</source>
        <translation>समान</translation>
    </message>
    <message>
        <source>same size and time</source>
        <translation>समान आकार और समय</translation>
    </message>
    <message>
        <source>folder vs. file</source>
        <translation>फ़ोल्डर/फ़ाइल</translation>
    </message>
    <message>
        <source>file vs. folder</source>
        <translation>फ़ाइल/फ़ोल्डर</translation>
    </message>
    <message numerus="yes">
        <source>%n file(s) (%1) to the right</source>
        <translation>
            <numerusform>%n फ़ाइल (%1) दाईं ओर</numerusform>
            <numerusform>%n फ़ाइलें (%1) दाईं ओर</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>%n file(s) (%1) to the left</source>
        <translation>
            <numerusform>%n फ़ाइल (%1) बाईं ओर</numerusform>
            <numerusform>%n फ़ाइलें (%1) बाईं ओर</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>%n new folder(s) on the right</source>
        <translation>
            <numerusform>दाईं ओर %n नया फ़ोल्डर</numerusform>
            <numerusform>दाईं ओर %n नए फ़ोल्डर</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>%n new folder(s) on the left</source>
        <translation>
            <numerusform>बाईं ओर %n नया फ़ोल्डर</numerusform>
            <numerusform>बाईं ओर %n नए फ़ोल्डर</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>%n to delete on the right</source>
        <translation>
            <numerusform>दाईं ओर %n हटाना है</numerusform>
            <numerusform>दाईं ओर %n हटाने हैं</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>%n to delete on the left</source>
        <translation>
            <numerusform>बाईं ओर %n हटाना है</numerusform>
            <numerusform>बाईं ओर %n हटाने हैं</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>%n conflict(s) skipped</source>
        <translation>
            <numerusform>%n टकराव छोड़ा गया</numerusform>
            <numerusform>%n टकराव छोड़े गए</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>Nothing to do: %n identical file(s)</source>
        <translation>
            <numerusform>करने को कुछ नहीं: %n समान फ़ाइल</numerusform>
            <numerusform>करने को कुछ नहीं: %n समान फ़ाइलें</numerusform>
        </translation>
    </message>
    <message>
        <source>Nothing to do</source>
        <translation>करने को कुछ नहीं</translation>
    </message>
    <message>
        <source>, </source>
        <comment>list separator in the sync summary</comment>
        <translation>, </translation>
    </message>
</context>
<context>
    <name>s3fm::SyncDialog</name>
    <message>
        <source>Synchronize Folders</source>
        <translation>फ़ोल्डर सिंक करें</translation>
    </message>
    <message>
        <source>Left:</source>
        <translation>बायाँ:</translation>
    </message>
    <message>
        <source>Right:</source>
        <translation>दायाँ:</translation>
    </message>
    <message>
        <source>Left → right (update the right folder)</source>
        <translation>बाएँ → दाएँ (दाएँ फ़ोल्डर को अपडेट करें)</translation>
    </message>
    <message>
        <source>Right → left (update the left folder)</source>
        <translation>दाएँ → बाएँ (बाएँ फ़ोल्डर को अपडेट करें)</translation>
    </message>
    <message>
        <source>Both ways (newer files win)</source>
        <translation>दोनों ओर (नई फ़ाइलें जीतती हैं)</translation>
    </message>
    <message>
        <source>&amp;Direction:</source>
        <translation>दिशा(&amp;D):</translation>
    </message>
    <message>
        <source>&amp;Mirror: delete what is not in the source</source>
        <translation>मिरर: जो स्रोत में नहीं है उसे हटाएँ(&amp;M)</translation>
    </message>
    <message>
        <source>Also replaces a folder by a file of the same name, or the other way round. Two-way synchronization never deletes.</source>
        <translation>समान नाम की फ़ाइल से फ़ोल्डर को (या उल्टा) भी बदलता है। दोनों ओर का सिंक कभी कुछ नहीं हटाता।</translation>
    </message>
    <message>
        <source>Compare modification &amp;times</source>
        <translation>संशोधन समय की तुलना करें(&amp;T)</translation>
    </message>
    <message>
        <source> s</source>
        <comment>seconds</comment>
        <translation> से.</translation>
    </message>
    <message>
        <source>T&amp;olerance:</source>
        <translation>सहनशीलता(&amp;O):</translation>
    </message>
    <message>
        <source>Compare the co&amp;ntent of files with the same size</source>
        <translation>समान आकार वाली फ़ाइलों की सामग्री की तुलना करें(&amp;N)</translation>
    </message>
    <message>
        <source>Local files are read; S3 objects are compared by ETag and stored checksums. S3 times are upload times, so without this check files uploaded after their local copy was changed look newer.</source>
        <translation>स्थानीय फ़ाइलें पढ़ी जाती हैं; S3 ऑब्जेक्ट की तुलना ETag और सहेजे गए चेकसम से होती है। S3 समय अपलोड का समय है, इसलिए इस जाँच के बिना वे फ़ाइलें नई लगती हैं जो अपनी स्थानीय प्रति बदलने के बाद अपलोड हुई थीं।</translation>
    </message>
    <message>
        <source>everything</source>
        <translation>सब कुछ</translation>
    </message>
    <message>
        <source>e.g. *.tmp; .git</source>
        <translation>जैसे *.tmp; .git</translation>
    </message>
    <message>
        <source>Wildcards separated by &apos;;&apos;. A pattern with &apos;/&apos; matches the relative path, otherwise the name. Excluded items are neither copied nor deleted.</source>
        <translation>&apos;;&apos; से अलग किए गए वाइल्डकार्ड। &apos;/&apos; वाला पैटर्न सापेक्ष पथ से मिलाया जाता है, अन्यथा नाम से। बाहर रखे गए आइटम न कॉपी होते हैं, न हटाए जाते हैं।</translation>
    </message>
    <message>
        <source>&amp;Include:</source>
        <translation>शामिल करें(&amp;I):</translation>
    </message>
    <message>
        <source>E&amp;xclude:</source>
        <translation>बाहर रखें(&amp;X):</translation>
    </message>
    <message>
        <source>&amp;Compare</source>
        <translation>तुलना करें(&amp;C)</translation>
    </message>
    <message>
        <source>Planned changes</source>
        <translation>नियोजित बदलाव</translation>
    </message>
    <message>
        <source>Show &amp;unchanged items</source>
        <translation>अपरिवर्तित आइटम दिखाएँ(&amp;U)</translation>
    </message>
    <message>
        <source>&lt;small&gt;Nothing changes until you click Synchronize: the list above is a dry run. Uncheck rows to skip them, or right-click to choose another action. The work runs in the Transfers panel.&lt;/small&gt;</source>
        <translation>&lt;small&gt;जब तक आप सिंक पर क्लिक नहीं करते, कुछ नहीं बदलता: ऊपर की सूची एक परीक्षण रन है। पंक्तियाँ छोड़ने के लिए उनका चयन हटाएँ, या कोई दूसरी क्रिया चुनने के लिए राइट-क्लिक करें। काम ट्रांसफ़र पैनल में चलता है।&lt;/small&gt;</translation>
    </message>
    <message>
        <source>&amp;Synchronize</source>
        <translation>सिंक करें(&amp;S)</translation>
    </message>
    <message>
        <source>No provider for this location</source>
        <translation>इस स्थान के लिए कोई प्रदाता नहीं</translation>
    </message>
    <message>
        <source>Sto&amp;p</source>
        <translation>रोकें(&amp;P)</translation>
    </message>
    <message>
        <source>Scanning…</source>
        <translation>स्कैन हो रहा है…</translation>
    </message>
    <message numerus="yes">
        <source>Scanning… %n item(s)</source>
        <translation>
            <numerusform>स्कैन हो रहा है… %n आइटम</numerusform>
            <numerusform>स्कैन हो रहा है… %n आइटम</numerusform>
        </translation>
    </message>
    <message>
        <source>Comparing contents… %1 of %2</source>
        <translation>सामग्री की तुलना हो रही है… %2 में से %1</translation>
    </message>
    <message>
        <source>Comparison cancelled</source>
        <translation>तुलना रद्द की गई</translation>
    </message>
    <message numerus="yes">
        <source>%n item(s) compared</source>
        <translation>
            <numerusform>%n आइटम की तुलना हुई</numerusform>
            <numerusform>%n आइटम की तुलना हुई</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>%n not verified by content</source>
        <translation>
            <numerusform>%n सामग्री से सत्यापित नहीं</numerusform>
            <numerusform>%n सामग्री से सत्यापित नहीं</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>%n content check(s) failed</source>
        <translation>
            <numerusform>%n सामग्री जाँच विफल रही</numerusform>
            <numerusform>%n सामग्री जाँचें विफल रहीं</numerusform>
        </translation>
    </message>
    <message>
        <source>, </source>
        <comment>list separator in the sync status</comment>
        <translation>, </translation>
    </message>
    <message>
        <source>Click Compare to see what would change.</source>
        <translation>क्या बदलेगा, यह देखने के लिए तुलना करें पर क्लिक करें।</translation>
    </message>
    <message>
        <source>The comparison options changed: compare again.</source>
        <translation>तुलना के विकल्प बदल गए: फिर से तुलना करें।</translation>
    </message>
    <message>
        <source>Copy to the &amp;Right</source>
        <translation>दाईं ओर कॉपी करें(&amp;R)</translation>
    </message>
    <message>
        <source>Copy to the &amp;Left</source>
        <translation>बाईं ओर कॉपी करें(&amp;L)</translation>
    </message>
    <message>
        <source>Delete on the Ri&amp;ght</source>
        <translation>दाईं ओर हटाएँ(&amp;G)</translation>
    </message>
    <message>
        <source>Delete on the L&amp;eft</source>
        <translation>बाईं ओर हटाएँ(&amp;E)</translation>
    </message>
    <message>
        <source>S&amp;kip</source>
        <translation>छोड़ें(&amp;K)</translation>
    </message>
    <message>
        <source>Back to the Proposed &amp;Action</source>
        <translation>सुझाई गई क्रिया पर लौटें(&amp;A)</translation>
    </message>
    <message numerus="yes">
        <source>The synchronization deletes %n item(s) (folders with everything in them). Deleted files cannot be restored unless the bucket keeps versions. Continue?</source>
        <translation>
            <numerusform>सिंक %n आइटम हटाता है (फ़ोल्डर अपनी पूरी सामग्री के साथ)। हटाई गई फ़ाइलें तब तक वापस नहीं लाई जा सकतीं जब तक बकेट संस्करण नहीं रखता। जारी रखें?</numerusform>
            <numerusform>सिंक %n आइटम हटाता है (फ़ोल्डर अपनी पूरी सामग्री के साथ)। हटाई गई फ़ाइलें तब तक वापस नहीं लाई जा सकतीं जब तक बकेट संस्करण नहीं रखता। जारी रखें?</numerusform>
        </translation>
    </message>
</context>
<context>
    <name>s3fm::SyncPlanModel</name>
    <message>
        <source>copy →</source>
        <comment>sync action: copy from the left panel to the right one</comment>
        <translation>कॉपी →</translation>
    </message>
    <message>
        <source>← copy</source>
        <comment>sync action: copy from the right panel to the left one</comment>
        <translation>← कॉपी</translation>
    </message>
    <message>
        <source>delete right</source>
        <comment>sync action: delete in the right panel</comment>
        <translation>दाईं ओर हटाएँ</translation>
    </message>
    <message>
        <source>delete left</source>
        <comment>sync action: delete in the left panel</comment>
        <translation>बाईं ओर हटाएँ</translation>
    </message>
    <message>
        <source>A file on one side and a folder on the other: choose what to keep.</source>
        <translation>एक ओर फ़ाइल है और दूसरी ओर फ़ोल्डर: चुनें कि क्या रखना है।</translation>
    </message>
    <message>
        <source>Both sides changed and neither is newer: choose what to keep.</source>
        <translation>दोनों ओर बदलाव हुए हैं और कोई भी नया नहीं है: चुनें कि क्या रखना है।</translation>
    </message>
    <message>
        <source>This folder holds items left out by the filters, so it is never deleted as a whole.</source>
        <translation>इस फ़ोल्डर में फ़िल्टर द्वारा बाहर रखे गए आइटम हैं, इसलिए इसे कभी पूरा नहीं हटाया जाता।</translation>
    </message>
    <message>
        <source>The content could not be checked.</source>
        <translation>सामग्री की जाँच नहीं की जा सकी।</translation>
    </message>
    <message>
        <source>Name</source>
        <translation>नाम</translation>
    </message>
    <message>
        <source>Left Size</source>
        <translation>बायाँ आकार</translation>
    </message>
    <message>
        <source>Left Modified</source>
        <translation>बायाँ संशोधित</translation>
    </message>
    <message>
        <source>Action</source>
        <translation>क्रिया</translation>
    </message>
    <message>
        <source>Right Modified</source>
        <translation>दायाँ संशोधित</translation>
    </message>
    <message>
        <source>Right Size</source>
        <translation>दायाँ आकार</translation>
    </message>
    <message>
        <source>Comparison</source>
        <translation>तुलना</translation>
    </message>
</context>
<context>
    <name>s3fm::TargetDialog</name>
    <message>
        <source>&amp;Options</source>
        <translation>विकल्प(&amp;O)</translation>
    </message>
    <message>
        <source>Ask</source>
        <translation>पूछें</translation>
    </message>
    <message>
        <source>Overwrite</source>
        <translation>ओवरराइट करें</translation>
    </message>
    <message>
        <source>Skip</source>
        <translation>छोड़ें</translation>
    </message>
    <message>
        <source>Keep both (rename the new file)</source>
        <translation>दोनों रखें (नई फ़ाइल का नाम बदलें)</translation>
    </message>
    <message>
        <source>Overwrite if newer</source>
        <translation>अधिक नई होने पर ओवरराइट करें</translation>
    </message>
    <message>
        <source>Overwrite if the size differs</source>
        <translation>आकार अलग होने पर ओवरराइट करें</translation>
    </message>
    <message>
        <source>If a file exists:</source>
        <translation>यदि फ़ाइल मौजूद हो:</translation>
    </message>
    <message>
        <source>e.g. *.jpg; *.png (empty: everything)</source>
        <translation>जैसे *.jpg; *.png (खाली: सब कुछ)</translation>
    </message>
    <message>
        <source>Only files matching:</source>
        <translation>केवल मेल खाने वाली फ़ाइलें:</translation>
    </message>
    <message>
        <source>e.g. *.tmp; .git; build/*</source>
        <translation>जैसे *.tmp; .git; build/*</translation>
    </message>
    <message>
        <source>Exclude:</source>
        <translation>बाहर रखें:</translation>
    </message>
    <message>
        <source>Verify integrity after transfer (size, MD5/ETag)</source>
        <translation>ट्रांसफ़र के बाद इंटीग्रिटी सत्यापित करें (आकार, MD5/ETag)</translation>
    </message>
    <message>
        <source>Preserve modification times</source>
        <translation>संशोधन समय सुरक्षित रखें</translation>
    </message>
    <message>
        <source>Follow symbolic links (otherwise skip them)</source>
        <translation>सिंबॉलिक लिंक का अनुसरण करें (अन्यथा उन्हें छोड़ें)</translation>
    </message>
    <message>
        <source>Connection default</source>
        <translation>कनेक्शन डिफ़ॉल्ट</translation>
    </message>
    <message>
        <source>S3 storage class:</source>
        <translation>S3 स्टोरेज क्लास:</translation>
    </message>
    <message>
        <source>S3 encryption:</source>
        <translation>S3 एन्क्रिप्शन:</translation>
    </message>
</context>
<context>
    <name>s3fm::TransferDock</name>
    <message>
        <source>Transfers</source>
        <translation>ट्रांसफ़र</translation>
    </message>
    <message>
        <source>Pause</source>
        <translation>रोकें</translation>
    </message>
    <message>
        <source>Resume</source>
        <translation>फिर से शुरू करें</translation>
    </message>
    <message>
        <source>Cancel</source>
        <translation>रद्द करें</translation>
    </message>
    <message>
        <source>Retry Failed</source>
        <translation>विफल को पुनः प्रयास करें</translation>
    </message>
    <message>
        <source>Move Up</source>
        <translation>ऊपर ले जाएँ</translation>
    </message>
    <message>
        <source>Move Down</source>
        <translation>नीचे ले जाएँ</translation>
    </message>
    <message>
        <source>Remove</source>
        <translation>हटाएँ</translation>
    </message>
    <message>
        <source>Pause All</source>
        <translation>सभी रोकें</translation>
    </message>
    <message>
        <source>Resume All</source>
        <translation>सभी फिर से शुरू करें</translation>
    </message>
    <message>
        <source>Clear Finished</source>
        <translation>पूर्ण हटाएँ</translation>
    </message>
    <message>
        <source>Settings…</source>
        <translation>सेटिंग्स…</translation>
    </message>
    <message>
        <source>%1 running, %2 queued</source>
        <translation>%1 चल रहे, %2 कतार में</translation>
    </message>
    <message>
        <source>%1 running</source>
        <translation>%1 चल रहे</translation>
    </message>
    <message>
        <source>Transfer Error</source>
        <translation>ट्रांसफ़र त्रुटि</translation>
    </message>
    <message>
        <source>Cancel Transfer</source>
        <translation>ट्रांसफ़र रद्द करें</translation>
    </message>
    <message>
        <source>Cancel &quot;%1&quot;? Partially transferred files are discarded.</source>
        <translation>&quot;%1&quot; रद्द करें? आंशिक रूप से ट्रांसफ़र की गई फ़ाइलें हटा दी जाएँगी।</translation>
    </message>
    <message>
        <source>Remove Transfer</source>
        <translation>ट्रांसफ़र हटाएँ</translation>
    </message>
    <message>
        <source>Remove &quot;%1&quot;? It has not finished; partial data is discarded.</source>
        <translation>&quot;%1&quot; हटाएँ? यह पूरा नहीं हुआ है; आंशिक डेटा हटा दिया जाएगा।</translation>
    </message>
</context>
<context>
    <name>s3fm::TransferJob</name>
    <message numerus="yes">
        <source>%n item(s)</source>
        <translation>
            <numerusform>%n आइटम</numerusform>
            <numerusform>%n आइटम</numerusform>
        </translation>
    </message>
    <message>
        <source>Copy %1 to %2</source>
        <translation>%1 को %2 में कॉपी करें</translation>
    </message>
    <message>
        <source>Move %1 to %2</source>
        <translation>%1 को %2 में ले जाएँ</translation>
    </message>
    <message>
        <source>Delete %1</source>
        <translation>%1 हटाएँ</translation>
    </message>
    <message>
        <source>Synchronize %1 to %2</source>
        <translation>%1 को %2 में सिंक करें</translation>
    </message>
    <message>
        <source>No provider for this location</source>
        <translation>इस स्थान के लिए कोई प्रदाता नहीं</translation>
    </message>
    <message>
        <source>Source and destination are the same</source>
        <translation>स्रोत और गंतव्य एक ही हैं</translation>
    </message>
    <message>
        <source>Cannot copy a folder into itself</source>
        <translation>किसी फ़ोल्डर को उसी के अंदर कॉपी नहीं किया जा सकता</translation>
    </message>
    <message>
        <source>No free name found</source>
        <translation>कोई खाली नाम नहीं मिला</translation>
    </message>
    <message>
        <source>Invalid synchronization job</source>
        <translation>अमान्य सिंक कार्य</translation>
    </message>
    <message>
        <source>A folder with this name already exists</source>
        <translation>इस नाम का फ़ोल्डर पहले से मौजूद है</translation>
    </message>
</context>
<context>
    <name>s3fm::TransferModel</name>
    <message>
        <source>Queued</source>
        <translation>कतार में</translation>
    </message>
    <message>
        <source>Paused</source>
        <translation>रुका हुआ</translation>
    </message>
    <message numerus="yes">
        <source>Done, %n skipped</source>
        <translation>
            <numerusform>पूर्ण, %n छोड़ा गया</numerusform>
            <numerusform>पूर्ण, %n छोड़े गए</numerusform>
        </translation>
    </message>
    <message>
        <source>Done</source>
        <translation>पूर्ण</translation>
    </message>
    <message>
        <source>Failed</source>
        <translation>विफल</translation>
    </message>
    <message>
        <source>Cancelled</source>
        <translation>रद्द किया गया</translation>
    </message>
    <message>
        <source>Starting</source>
        <translation>शुरू हो रहा है</translation>
    </message>
    <message>
        <source>Scanning</source>
        <translation>स्कैन हो रहा है</translation>
    </message>
    <message>
        <source>Deleting</source>
        <translation>हटाया जा रहा है</translation>
    </message>
    <message>
        <source>Moving</source>
        <translation>ले जाया जा रहा है</translation>
    </message>
    <message>
        <source>Synchronizing</source>
        <translation>सिंक हो रहा है</translation>
    </message>
    <message>
        <source>Copying</source>
        <translation>कॉपी हो रहा है</translation>
    </message>
    <message>
        <source>Finishing</source>
        <translation>समाप्त हो रहा है</translation>
    </message>
    <message numerus="yes">
        <source>(%n error(s))</source>
        <translation>
            <numerusform>(%n त्रुटि)</numerusform>
            <numerusform>(%n त्रुटियाँ)</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>%n item(s)</source>
        <translation>
            <numerusform>%n आइटम</numerusform>
            <numerusform>%n आइटम</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>%1 / %n file(s)</source>
        <translation>
            <numerusform>%1 / %n फ़ाइल</numerusform>
            <numerusform>%1 / %n फ़ाइलें</numerusform>
        </translation>
    </message>
    <message>
        <source>Transfer</source>
        <translation>ट्रांसफ़र</translation>
    </message>
    <message>
        <source>Status</source>
        <translation>स्थिति</translation>
    </message>
    <message>
        <source>Progress</source>
        <translation>प्रगति</translation>
    </message>
    <message>
        <source>Size</source>
        <translation>आकार</translation>
    </message>
    <message>
        <source>Speed</source>
        <translation>गति</translation>
    </message>
    <message>
        <source>Time Left</source>
        <translation>शेष समय</translation>
    </message>
</context>
<context>
    <name>s3fm::TransferSettingsPage</name>
    <message>
        <source> MiB</source>
        <translation> MiB</translation>
    </message>
    <message>
        <source> KiB/s</source>
        <translation> KiB/s</translation>
    </message>
    <message>
        <source>Unlimited</source>
        <translation>असीमित</translation>
    </message>
    <message>
        <source>Resume interrupted transfers automatically at startup</source>
        <translation>स्टार्टअप पर बाधित ट्रांसफ़र अपने-आप फिर से शुरू करें</translation>
    </message>
    <message>
        <source>Transfers at the same time:</source>
        <translation>एक साथ ट्रांसफ़र:</translation>
    </message>
    <message>
        <source>Files per transfer in parallel:</source>
        <translation>प्रति ट्रांसफ़र समानांतर फ़ाइलें:</translation>
    </message>
    <message>
        <source>Parts per file in parallel:</source>
        <translation>प्रति फ़ाइल समानांतर पार्ट:</translation>
    </message>
    <message>
        <source>Multipart above:</source>
        <translation>इससे ऊपर मल्टीपार्ट:</translation>
    </message>
    <message>
        <source>Part size:</source>
        <translation>पार्ट आकार:</translation>
    </message>
    <message>
        <source>Bandwidth limit:</source>
        <translation>बैंडविड्थ सीमा:</translation>
    </message>
    <message>
        <source>Retries per file:</source>
        <translation>प्रति फ़ाइल पुनः प्रयास:</translation>
    </message>
    <message>
        <source>&lt;small&gt;Part sizes grow automatically for very large files (S3 allows at most 10,000 parts). Changes apply to transfers started afterwards; the bandwidth limit applies immediately.&lt;/small&gt;</source>
        <translation>&lt;small&gt;बहुत बड़ी फ़ाइलों के लिए पार्ट आकार अपने-आप बढ़ जाता है (S3 अधिकतम 10,000 पार्ट की अनुमति देता है)। परिवर्तन बाद में शुरू किए गए ट्रांसफ़र पर लागू होते हैं; बैंडविड्थ सीमा तुरंत लागू होती है।&lt;/small&gt;</translation>
    </message>
</context>
<context>
    <name>s3fm::UpdateChecker</name>
    <message>
        <source>The update information from GitHub is not valid.</source>
        <translation>GitHub से मिली अपडेट जानकारी मान्य नहीं है।</translation>
    </message>
    <message>
        <source>GitHub did not answer in time.</source>
        <translation>GitHub ने समय पर उत्तर नहीं दिया।</translation>
    </message>
    <message>
        <source>No release was found on GitHub.</source>
        <translation>GitHub पर कोई रिलीज़ नहीं मिली।</translation>
    </message>
    <message>
        <source>Could not reach GitHub.</source>
        <translation>GitHub तक नहीं पहुँच सके।</translation>
    </message>
</context>
<context>
    <name>s3fm::VersionHistoryDialog</name>
    <message>
        <source>Version History — %1</source>
        <translation>संस्करण इतिहास — %1</translation>
    </message>
    <message>
        <source>Versions</source>
        <translation>संस्करण</translation>
    </message>
    <message>
        <source>Modified</source>
        <translation>संशोधित</translation>
    </message>
    <message>
        <source>Size</source>
        <translation>आकार</translation>
    </message>
    <message>
        <source>Storage class</source>
        <translation>स्टोरेज क्लास</translation>
    </message>
    <message>
        <source>State</source>
        <translation>अवस्था</translation>
    </message>
    <message>
        <source>Version ID</source>
        <translation>संस्करण ID</translation>
    </message>
    <message>
        <source>&amp;View</source>
        <translation>देखें(&amp;V)</translation>
    </message>
    <message>
        <source>&amp;Download…</source>
        <translation>डाउनलोड करें(&amp;D)…</translation>
    </message>
    <message>
        <source>&amp;Restore as Current</source>
        <translation>वर्तमान के रूप में पुनर्स्थापित करें(&amp;R)</translation>
    </message>
    <message>
        <source>Delete &amp;Permanently…</source>
        <translation>स्थायी रूप से हटाएँ(&amp;P)…</translation>
    </message>
    <message>
        <source>&amp;Undelete</source>
        <translation>हटाना पूर्ववत करें(&amp;U)</translation>
    </message>
    <message>
        <source>Bypass governance-mode retention when deleting</source>
        <translation>हटाते समय गवर्नेंस-मोड रिटेंशन बायपास करें</translation>
    </message>
    <message>
        <source>Refresh</source>
        <translation>रीफ़्रेश करें</translation>
    </message>
    <message>
        <source>Loading versions…</source>
        <translation>संस्करण लोड हो रहे हैं…</translation>
    </message>
    <message>
        <source>Delete marker (object deleted)</source>
        <translation>डिलीट मार्कर (ऑब्जेक्ट हटाया गया)</translation>
    </message>
    <message>
        <source>Delete marker</source>
        <translation>डिलीट मार्कर</translation>
    </message>
    <message>
        <source>Current</source>
        <translation>वर्तमान</translation>
    </message>
    <message>
        <source>Previous</source>
        <translation>पिछला</translation>
    </message>
    <message>
        <source>No versions found.</source>
        <translation>कोई संस्करण नहीं मिला।</translation>
    </message>
    <message numerus="yes">
        <source>%n version(s) and delete marker(s).</source>
        <translation>
            <numerusform>%n संस्करण या डिलीट मार्कर।</numerusform>
            <numerusform>%n संस्करण और डिलीट मार्कर।</numerusform>
        </translation>
    </message>
    <message>
        <source>Working…</source>
        <translation>काम चल रहा है…</translation>
    </message>
    <message>
        <source>Download Version</source>
        <translation>संस्करण डाउनलोड करें</translation>
    </message>
    <message>
        <source>Saved %1</source>
        <translation>%1 सहेजा गया</translation>
    </message>
    <message>
        <source>The selected version is the current version again.</source>
        <translation>चयनित संस्करण फिर से वर्तमान संस्करण है।</translation>
    </message>
    <message>
        <source>Delete Versions</source>
        <translation>संस्करण हटाएँ</translation>
    </message>
    <message numerus="yes">
        <source>Permanently delete %n version(s)? This cannot be undone.</source>
        <translation>
            <numerusform>%n संस्करण को स्थायी रूप से हटाएँ? इसे पूर्ववत नहीं किया जा सकता।</numerusform>
            <numerusform>%n संस्करणों को स्थायी रूप से हटाएँ? इसे पूर्ववत नहीं किया जा सकता।</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>Deleted %n version(s).</source>
        <translation>
            <numerusform>%n संस्करण हटाया गया।</numerusform>
            <numerusform>%n संस्करण हटाए गए।</numerusform>
        </translation>
    </message>
    <message>
        <source>The object is back.</source>
        <translation>ऑब्जेक्ट वापस आ गया है।</translation>
    </message>
</context>
<context>
    <name>s3fm::ViewerDialog</name>
    <message>
        <source>View — %1</source>
        <translation>देखें — %1</translation>
    </message>
    <message>
        <source> — showing the first %1</source>
        <translation> — पहले %1 दिखाए जा रहे हैं</translation>
    </message>
    <message>
        <source> — binary (%1), first %2 shown as hex</source>
        <translation> — बाइनरी (%1), पहले %2 हेक्स के रूप में दिखाए गए</translation>
    </message>
    <message>
        <source>Open in Default Application</source>
        <translation>डिफ़ॉल्ट एप्लिकेशन में खोलें</translation>
    </message>
</context>
</TS>
