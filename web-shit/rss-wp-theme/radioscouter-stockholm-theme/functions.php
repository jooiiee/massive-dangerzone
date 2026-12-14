<?php
/**
 * RadioScouter Stockholm – temafunktioner
 *
 * @package RadioScouter
 */

if ( ! defined( 'ABSPATH' ) ) {
	exit; // Avsluta om filen anropas direkt.
}

define( 'RADIOSCOUTER_VERSION', '1.7.2' );
define( 'RADIOSCOUTER_INFO_CARDS', 3 );

require get_template_directory() . '/inc/customizer.php';
require get_template_directory() . '/inc/template-tags.php';

/**
 * 1. Grundläggande temastöd
 */
function radioscouter_setup() {
	load_theme_textdomain( 'radioscouter', get_template_directory() . '/languages' );

	add_theme_support( 'automatic-feed-links' );
	add_theme_support( 'title-tag' );

	add_theme_support( 'post-thumbnails' );
	set_post_thumbnail_size( 800, 480, true );
	add_image_size( 'radioscouter-card', 600, 360, true );

	register_nav_menus(
		array(
			'primary' => __( 'Huvudmeny (Toppmeny)', 'radioscouter' ),
			'footer'  => __( 'Sidfotsmeny (Footer)', 'radioscouter' ),
		)
	);

	add_theme_support(
		'html5',
		array( 'search-form', 'gallery', 'caption', 'style', 'script', 'navigation-widgets' )
	);

	// Logotypen laddas upp under Anpassa → Webbplatsidentitet (den helt vita versionen,
	// eftersom sidhuvud och sidfot är lila). Bildstorleken räcker för högupplösta skärmar.
	add_theme_support(
		'custom-logo',
		array(
			'height'      => 120,
			'width'       => 600,
			'flex-height' => true,
			'flex-width'  => true,
		)
	);
	add_image_size( 'radioscouter-logo', 600, 120 );

	// Blockredigeraren.
	add_theme_support( 'align-wide' );
	add_theme_support( 'responsive-embeds' );
	add_theme_support( 'editor-styles' );
	add_editor_style( 'assets/fonts/fonts.css' );
}
add_action( 'after_setup_theme', 'radioscouter_setup' );

/**
 * Innehållsbredd för inbäddningar och bilder.
 */
function radioscouter_content_width() {
	$GLOBALS['content_width'] = 840;
}
add_action( 'after_setup_theme', 'radioscouter_content_width', 0 );

/**
 * Typsnitten (Raleway Extra Bold, Roboto Regular och Roboto Thin) ligger i temat
 * under assets/fonts/ så att besökare inte skickas vidare till Google (GDPR).
 */
function radioscouter_preload_fonts() {
	$fonts = array( 'roboto-400.woff', 'rss-rubrik-800.woff' );

	foreach ( $fonts as $font ) {
		printf(
			'<link rel="preload" href="%s" as="font" type="font/woff" crossorigin>' . "
",
			esc_url( get_template_directory_uri() . '/assets/fonts/' . $font )
		);
	}
}
add_action( 'wp_head', 'radioscouter_preload_fonts', 1 );

/**
 * 2. Stilmallar och skript
 */
function radioscouter_scripts() {
	wp_enqueue_style(
		'radioscouter-fonts',
		get_template_directory_uri() . '/assets/fonts/fonts.css',
		array(),
		RADIOSCOUTER_VERSION
	);

	wp_enqueue_style(
		'radioscouter-style',
		get_stylesheet_uri(),
		array( 'radioscouter-fonts' ),
		RADIOSCOUTER_VERSION
	);

	wp_enqueue_script(
		'radioscouter-navigation',
		get_template_directory_uri() . '/js/navigation.js',
		array(),
		RADIOSCOUTER_VERSION,
		true
	);
}
add_action( 'wp_enqueue_scripts', 'radioscouter_scripts' );

/**
 * Byter klassen no-js mot js så att mobilmenyn bara döljs när JavaScript körs.
 */
function radioscouter_js_class() {
	wp_print_inline_script_tag( "document.documentElement.classList.replace('no-js','js');" );
}
add_action( 'wp_head', 'radioscouter_js_class', 0 );

/**
 * 3. Knappar i profilfärgerna: stilar på knappblocket och färdiga mönster
 *
 * Stilarna väljs under Stilar i blockets inställningar. Mönstren (Knapp Lila,
 * Knapp Röd, Knapp Grön, Knapp Blå) finns under Mönster → RadioScouter i
 * blockinfogaren. Texten är vit i rubriktypsnittet, även vid hovring och fokus.
 */
function radioscouter_button_styles() {
	return array(
		'rss-purple' => array( __( 'Lila', 'radioscouter' ), '#621388', __( 'Knapp Lila', 'radioscouter' ) ),
		'rss-rust'   => array( __( 'Roströd', 'radioscouter' ), '#882813', __( 'Knapp Röd', 'radioscouter' ) ),
		'rss-green'  => array( __( 'Scoutgrön', 'radioscouter' ), '#398813', __( 'Knapp Grön', 'radioscouter' ) ),
		'rss-teal'   => array( __( 'Petrolblå', 'radioscouter' ), '#137388', __( 'Knapp Blå', 'radioscouter' ) ),
	);
}

function radioscouter_register_block_styles() {
	foreach ( radioscouter_button_styles() as $name => $style ) {
		$link = sprintf( '.wp-block-button.is-style-%s .wp-block-button__link', $name );

		register_block_style(
			'core/button',
			array(
				'name'         => $name,
				'label'        => $style[0],
				'inline_style' => sprintf(
					'%1$s,%1$s:hover,%1$s:focus,%1$s:visited{background-color:%2$s;color:#fff;font-family:var(--wp--preset--font-family--raleway);font-weight:800;text-decoration:none;}' .
					'%1$s:hover,%1$s:focus{filter:brightness(0.88);}',
					$link,
					$style[1]
				),
			)
		);
	}
}
add_action( 'init', 'radioscouter_register_block_styles' );

function radioscouter_register_block_patterns() {
	register_block_pattern_category( 'radioscouter', array( 'label' => __( 'RadioScouter', 'radioscouter' ) ) );

	foreach ( radioscouter_button_styles() as $name => $style ) {
		register_block_pattern(
			'radioscouter/' . sanitize_title( $style[2] ),
			array(
				'title'      => $style[2],
				'categories' => array( 'radioscouter' ),
				'blockTypes' => array( 'core/buttons' ),
				'content'    => sprintf(
					'<!-- wp:buttons --><div class="wp-block-buttons"><!-- wp:button {"className":"is-style-%1$s"} --><div class="wp-block-button is-style-%1$s"><a class="wp-block-button__link wp-element-button">%2$s</a></div><!-- /wp:button --></div><!-- /wp:buttons -->',
					esc_attr( $name ),
					esc_html__( 'Knapp', 'radioscouter' )
				),
			)
		);
	}
}
add_action( 'init', 'radioscouter_register_block_patterns' );

/**
 * 4. Utdrag
 */
function radioscouter_excerpt_length() {
	return 22;
}
add_filter( 'excerpt_length', 'radioscouter_excerpt_length' );

function radioscouter_excerpt_more() {
	return '&hellip;';
}
add_filter( 'excerpt_more', 'radioscouter_excerpt_more' );

/**
 * 5. Kommentarer är avstängda på hela webbplatsen
 *
 * Inga kommentarer visas och inga nya tas emot, inte heller via pingbacks eller
 * direktanrop till wp-comments-post.php. Befintliga kommentarer ligger kvar i
 * databasen men visas aldrig.
 */
add_filter( 'comments_open', '__return_false', 20 );
add_filter( 'pings_open', '__return_false', 20 );
add_filter( 'comments_array', '__return_empty_array', 20 );
add_filter( 'feed_links_show_comments_feed', '__return_false' );

/**
 * Arkivrubriker visas utan prefix som "Kategori:" – bara namnet.
 */
add_filter( 'get_the_archive_title_prefix', '__return_empty_string' );
