<xsl:transform
    xmlns:xsl="http://www.w3.org/1999/XSL/Transform" version="1.0"
    xmlns:xh="http://www.w3.org/1999/xhtml"
    >
  <xsl:output method="text" encoding="UTF-8"/>
  <xsl:variable name="body" select="/xh:html/xh:body"/>
  <xsl:template match="xh:span[@class='summary-headword']">
    <xsl:value-of select="xh:a/@data-item"/>
    <xsl:text>&#x9;</xsl:text>
    <xsl:value-of select="concat('www/',$body/@data-proj,'/cbd/',$body/@data-glos, '/',xh:a/@data-item,'.html&#xa;')"/>
  </xsl:template>
  <xsl:template match="text()"/>
</xsl:transform>
