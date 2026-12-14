<?php
/**
 * Customizer: alla texter och uppgifter som visas av temat.
 *
 * Varje fält definieras en gång i radioscouter_customizer_fields() och hämtas
 * i mallarna med radioscouter_option( 'nyckel' ). Tomma fält döljs på webbplatsen.
 * Logotypen laddas upp under Webbplatsidentitet (WordPress inbyggda logotyp).
 *
 * @package RadioScouter
 */

if ( ! defined( 'ABSPATH' ) ) {
	exit;
}

/**
 * Sektioner i panelen "RadioScouter-temat".
 */
function radioscouter_customizer_sections() {
	return array(
		'radioscouter_header' => array(
			'title'       => __( 'Sidhuvud', 'radioscouter' ),
			'description' => __( 'Logotypen laddas upp under Webbplatsidentitet. Använd den helt vita logotypen, eftersom sidhuvudet är lila.', 'radioscouter' ),
		),
		'radioscouter_hero'   => array(
			'title'       => __( 'Startsida: toppsektion', 'radioscouter' ),
			'description' => __( 'Tomma fält döljs. Utan rubrik visas webbplatsens namn, utan text visas slogan.', 'radioscouter' ),
		),
		'radioscouter_info'   => array(
			'title'       => __( 'Startsida: infokort', 'radioscouter' ),
			'description' => __( 'Upp till tre kort under toppsektionen. Ett kort utan etikett och värde döljs.', 'radioscouter' ),
		),
		'radioscouter_news'   => array(
			'title'       => __( 'Startsida: nyheter', 'radioscouter' ),
			'description' => __( 'De tre senaste inläggen visas på startsidan. Innehållet på den statiska startsidan (Inställningar → Läsa) visas under nyheterna.', 'radioscouter' ),
		),
		'radioscouter_posts'  => array(
			'title' => __( 'Inlägg & arkiv', 'radioscouter' ),
		),
		'radioscouter_search' => array(
			'title' => __( 'Sök & 404-sida', 'radioscouter' ),
		),
		'radioscouter_footer' => array(
			'title'       => __( 'Kontakt & sidfot', 'radioscouter' ),
			'description' => __( 'I copyrightraden ersätts {år} med aktuellt år och {namn} med webbplatsens namn.', 'radioscouter' ),
		),
	);
}

/**
 * Alla fält. Typer: text, textarea, link (relativ eller absolut URL), email,
 * link_or_email (länk eller e-postadress), richtext (formaterad text med textredigerare),
 * page (val av en sida).
 */
function radioscouter_customizer_fields() {
	$fields = array(
		// Sidhuvud.
		'english_page'           => array( 'radioscouter_header', __( 'Engelsk sida', 'radioscouter' ), 'page', '', __( 'Sidan som den brittiska flaggan i sidhuvudet länkar till. Flaggan visas bara när en sida är vald. Sidans innehåll märks som engelska för skärmläsare.', 'radioscouter' ) ),
		'english_label'          => array( 'radioscouter_header', __( 'Engelsk sida: text för skärmläsare', 'radioscouter' ), 'text', __( 'In English', 'radioscouter' ), __( 'Läses upp av skärmläsare och visas när man håller muspekaren över flaggan.', 'radioscouter' ) ),
		'skip_link_label'        => array( 'radioscouter_header', __( 'Skärmläsarlänk: hoppa till innehållet', 'radioscouter' ), 'text', __( 'Hoppa till innehållet', 'radioscouter' ), __( 'Dold länk som visas när man trycker Tab. Låter skärmläsare och tangentbordsanvändare hoppa förbi menyn direkt till sidans innehåll.', 'radioscouter' ) ),

		// Startsida: toppsektion.
		'hero_title'             => array( 'radioscouter_hero', __( 'Rubrik', 'radioscouter' ), 'text', '' ),
		'hero_text'              => array( 'radioscouter_hero', __( 'Ingress', 'radioscouter' ), 'textarea', '' ),
		'hero_badges'            => array( 'radioscouter_hero', __( 'Brickor', 'radioscouter' ), 'textarea', '', __( 'En bricka per rad.', 'radioscouter' ) ),
		'hero_btn1_label'        => array( 'radioscouter_hero', __( 'Knapp 1: text', 'radioscouter' ), 'text', '' ),
		'hero_btn1_url'          => array( 'radioscouter_hero', __( 'Knapp 1: länk', 'radioscouter' ), 'link', '' ),
		'hero_btn2_label'        => array( 'radioscouter_hero', __( 'Knapp 2: text', 'radioscouter' ), 'text', '' ),
		'hero_btn2_url'          => array( 'radioscouter_hero', __( 'Knapp 2: länk', 'radioscouter' ), 'link', '' ),

		// Startsida: infokort.
		'info_contact_label'     => array( 'radioscouter_info', __( 'Text på kontaktknappen', 'radioscouter' ), 'text', __( 'Kontakta oss', 'radioscouter' ) ),
		'info_contact_url'       => array( 'radioscouter_info', __( 'Kontaktknapp: länk', 'radioscouter' ), 'link_or_email', '', __( 'En sida (t.ex. /kontakt/) eller en e-postadress. Lämna tomt för att länka till e-postadressen under Kontakt & sidfot.', 'radioscouter' ) ),

		// Startsida: nyheter.
		'news_eyebrow'           => array( 'radioscouter_news', __( 'Överrubrik', 'radioscouter' ), 'text', __( 'Nyheter', 'radioscouter' ) ),
		'news_heading'           => array( 'radioscouter_news', __( 'Rubrik', 'radioscouter' ), 'text', __( 'Aktuellt', 'radioscouter' ) ),
		'news_view_all'          => array( 'radioscouter_news', __( 'Länk till alla inlägg', 'radioscouter' ), 'text', __( 'Visa alla inlägg', 'radioscouter' ), __( 'Visas om en inläggssida är vald under Inställningar → Läsa.', 'radioscouter' ) ),

		// Inlägg & arkiv.
		'blog_title'             => array( 'radioscouter_posts', __( 'Rubrik på inläggslistan', 'radioscouter' ), 'text', __( 'Nyheter', 'radioscouter' ), __( 'Används när ingen inläggssida är vald. Annars visas sidans titel.', 'radioscouter' ) ),
		'read_more'              => array( 'radioscouter_posts', __( 'Läs mer-länk på korten', 'radioscouter' ), 'text', __( 'Läs mer', 'radioscouter' ) ),
		'byline_prefix'          => array( 'radioscouter_posts', __( 'Text före författarnamnet', 'radioscouter' ), 'text', __( 'Skrivet av', 'radioscouter' ) ),
		'tags_label'             => array( 'radioscouter_posts', __( 'Text före etiketter', 'radioscouter' ), 'text', __( 'Etiketter:', 'radioscouter' ) ),
		'prev_post_label'        => array( 'radioscouter_posts', __( 'Föregående inlägg', 'radioscouter' ), 'text', __( 'Föregående inlägg', 'radioscouter' ) ),
		'next_post_label'        => array( 'radioscouter_posts', __( 'Nästa inlägg', 'radioscouter' ), 'text', __( 'Nästa inlägg', 'radioscouter' ) ),
		'pagination_prev'        => array( 'radioscouter_posts', __( 'Sidnumrering: föregående', 'radioscouter' ), 'text', __( 'Föregående', 'radioscouter' ) ),
		'pagination_next'        => array( 'radioscouter_posts', __( 'Sidnumrering: nästa', 'radioscouter' ), 'text', __( 'Nästa', 'radioscouter' ) ),
		'no_posts_text'          => array( 'radioscouter_posts', __( 'Text när inga inlägg finns', 'radioscouter' ), 'text', __( 'Inga inlägg hittades.', 'radioscouter' ) ),

		// Sök & 404.
		'search_label'           => array( 'radioscouter_search', __( 'Sökfältets etikett (för skärmläsare)', 'radioscouter' ), 'text', __( 'Sök efter:', 'radioscouter' ) ),
		'search_placeholder'     => array( 'radioscouter_search', __( 'Platshållartext i sökfältet', 'radioscouter' ), 'text', __( 'Sök …', 'radioscouter' ) ),
		'search_button'          => array( 'radioscouter_search', __( 'Sökknapp', 'radioscouter' ), 'text', __( 'Sök', 'radioscouter' ) ),
		'search_title'           => array( 'radioscouter_search', __( 'Rubrik på sökresultat', 'radioscouter' ), 'text', __( 'Sökresultat för', 'radioscouter' ), __( 'Sökordet visas efter texten.', 'radioscouter' ) ),
		'search_none'            => array( 'radioscouter_search', __( 'Text när sökningen inte gav träffar', 'radioscouter' ), 'text', __( 'Inga träffar. Prova med andra sökord.', 'radioscouter' ) ),
		'404_title'              => array( 'radioscouter_search', __( '404: rubrik', 'radioscouter' ), 'text', __( 'Sidan kunde inte hittas', 'radioscouter' ) ),
		'404_text'               => array( 'radioscouter_search', __( '404: text', 'radioscouter' ), 'textarea', __( 'Sidan du letar efter finns inte eller har flyttats. Prova att söka eller gå till startsidan.', 'radioscouter' ) ),
		'404_home'               => array( 'radioscouter_search', __( '404: knapp till startsidan', 'radioscouter' ), 'text', __( 'Till startsidan', 'radioscouter' ) ),

		// Kontakt & sidfot.
		'contact_email'          => array( 'radioscouter_footer', __( 'E-postadress', 'radioscouter' ), 'email', '' ),
		'contact_location'       => array( 'radioscouter_footer', __( 'Ort / adress', 'radioscouter' ), 'textarea', '' ),
		'contact_email_label'    => array( 'radioscouter_footer', __( 'Etikett för e-post', 'radioscouter' ), 'text', __( 'E-post:', 'radioscouter' ) ),
		'footer_text'            => array( 'radioscouter_footer', __( 'Text under logotypen', 'radioscouter' ), 'textarea', '', __( 'Lämna tomt för att visa webbplatsens slogan.', 'radioscouter' ) ),
		'social_instagram'       => array( 'radioscouter_footer', __( 'Instagram: länk', 'radioscouter' ), 'link', '', __( 'Hela adressen, t.ex. https://www.instagram.com/…/. Ikonen visas under logotypen i sidfoten och öppnar sidan i en ny flik. Lämna tomt för att dölja.', 'radioscouter' ) ),
		'social_facebook'        => array( 'radioscouter_footer', __( 'Facebook: länk', 'radioscouter' ), 'link', '', __( 'Hela adressen, t.ex. https://www.facebook.com/…/. Lämna tomt för att dölja.', 'radioscouter' ) ),
		'footer_rich_text'       => array( 'radioscouter_footer', __( 'Text i sidfoten', 'radioscouter' ), 'richtext', '', __( 'Visas i en egen kolumn i sidfoten. Använd fet stil eller en rubrik för att ge kolumnen en rubrik. Lämna tomt för att dölja kolumnen.', 'radioscouter' ) ),
		'footer_links_heading'   => array( 'radioscouter_footer', __( 'Rubrik för sidfotsmenyn', 'radioscouter' ), 'text', __( 'Snabblänkar', 'radioscouter' ), __( 'Menyn väljs under Utseende → Menyer (plats: Sidfotsmeny).', 'radioscouter' ) ),
		'footer_contact_heading' => array( 'radioscouter_footer', __( 'Rubrik för kontaktuppgifter', 'radioscouter' ), 'text', __( 'Kontakt', 'radioscouter' ) ),
		'copyright'              => array( 'radioscouter_footer', __( 'Copyrightrad', 'radioscouter' ), 'text', '© {år} {namn}' ),
	);

	// Infokorten.
	for ( $i = 1; $i <= RADIOSCOUTER_INFO_CARDS; $i++ ) {
		/* translators: %d: kortets nummer. */
		$card = sprintf( __( 'Kort %d', 'radioscouter' ), $i );

		$fields[ "info_{$i}_label" ] = array( 'radioscouter_info', $card . ': ' . __( 'etikett', 'radioscouter' ), 'text', '' );
		$fields[ "info_{$i}_value" ] = array( 'radioscouter_info', $card . ': ' . __( 'värde', 'radioscouter' ), 'text', '' );
		$fields[ "info_{$i}_text" ]  = array( 'radioscouter_info', $card . ': ' . __( 'beskrivning', 'radioscouter' ), 'text', '' );
	}

	return $fields;
}

/**
 * Hämtar ett temavärde, med fältets standardvärde som reserv.
 *
 * @param string $key Fältnyckel utan prefixet "radioscouter_".
 * @return string
 */
function radioscouter_option( $key ) {
	static $fields = null;

	if ( null === $fields ) {
		$fields = radioscouter_customizer_fields();
	}

	$default = isset( $fields[ $key ] ) ? $fields[ $key ][3] : '';

	return (string) get_theme_mod( 'radioscouter_' . $key, $default );
}

/**
 * Sanerar ett fält som tar emot antingen en länk eller en e-postadress.
 * En e-postadress sparas som den är, allt annat som en länk.
 *
 * @param string $value Inmatat värde.
 * @return string
 */
function radioscouter_sanitize_link_or_email( $value ) {
	$value = trim( (string) $value );

	if ( is_email( $value ) ) {
		return sanitize_email( $value );
	}

	return esc_url_raw( $value );
}

/**
 * Registrerar panelen, sektionerna och fälten.
 */
function radioscouter_customize_register( $wp_customize ) {
	require_once get_template_directory() . '/inc/class-radioscouter-rich-text-control.php';

	$wp_customize->add_panel(
		'radioscouter',
		array(
			'title'    => __( 'RadioScouter-temat', 'radioscouter' ),
			'priority' => 30,
		)
	);

	foreach ( radioscouter_customizer_sections() as $id => $section ) {
		$wp_customize->add_section( $id, array_merge( $section, array( 'panel' => 'radioscouter' ) ) );
	}

	$sanitizers = array(
		'text'     => 'sanitize_text_field',
		'textarea' => 'sanitize_textarea_field',
		'link'     => 'esc_url_raw',
		'email'    => 'sanitize_email',
		'richtext'      => 'wp_kses_post',
		'link_or_email' => 'radioscouter_sanitize_link_or_email',
		'page'          => 'absint',
	);

	foreach ( radioscouter_customizer_fields() as $key => $field ) {
		list( $section, $label, $type, $default ) = $field;

		$wp_customize->add_setting(
			'radioscouter_' . $key,
			array(
				'default'           => $default,
				'sanitize_callback' => $sanitizers[ $type ],
			)
		);

		$control = array(
			'label'       => $label,
			'section'     => $section,
			// Länkar är textfält så att även relativa länkar (/kontakt/) och #ankare går att ange.
			'type'        => in_array( $type, array( 'link', 'link_or_email' ), true ) ? 'text' : $type,
			'description' => isset( $field[4] ) ? $field[4] : '',
		);

		if ( 'page' === $type ) {
			$control['type']           = 'dropdown-pages';
			$control['allow_addition'] = true; // Gör det möjligt att skapa sidan direkt i Anpassa.
		}

		if ( 'richtext' === $type ) {
			$control['type'] = 'radioscouter_richtext'; // Måste matcha kontrollens JavaScript.
			$wp_customize->add_control( new RadioScouter_Rich_Text_Control( $wp_customize, 'radioscouter_' . $key, $control ) );
		} else {
			$wp_customize->add_control( 'radioscouter_' . $key, $control );
		}
	}
}
add_action( 'customize_register', 'radioscouter_customize_register' );

/**
 * Laddar WordPress textredigerare och skriptet för formaterade textfält i Customizern.
 */
function radioscouter_customize_controls_scripts() {
	wp_enqueue_editor();
	wp_enqueue_script(
		'radioscouter-customizer-rich-text',
		get_template_directory_uri() . '/js/customizer-rich-text.js',
		array( 'customize-controls', 'jquery' ),
		RADIOSCOUTER_VERSION,
		true
	);
}
add_action( 'customize_controls_enqueue_scripts', 'radioscouter_customize_controls_scripts' );
