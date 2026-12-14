<?php
/**
 * Sökresultat
 *
 * @package RadioScouter
 */

get_header();
?>

<main id="primary" class="site-main container">
	<header class="page-header">
		<h1 class="page-title">
			<?php echo esc_html( radioscouter_option( 'search_title' ) ); ?>
			<span class="search-term">&rdquo;<?php echo esc_html( get_search_query() ); ?>&rdquo;</span>
		</h1>
		<?php get_search_form(); ?>
	</header>

	<?php get_template_part( 'template-parts/post-list', null, array( 'empty' => radioscouter_option( 'search_none' ) ) ); ?>
</main>

<?php
get_footer();
